# Introduction to yaml_config

**yaml_config** is Nomisma's YAML configuration framework for C++ applications.
It loads settings into typed C++ structures, validates them before application
startup, and generates configuration variants from structured configs.

## Beginner introduction

If you are new to the platform, you can start building and running apps without
learning how `yaml_config` works. Using it is optional. However, `yaml_config` is
designed to integrate with Nomisma's build system and application workflow, so adding
full configuration support to an app is relatively simple.

You can start with ordinary YAML files; config generation is optional. When you
need structured configs or configurations for different environments, these
conventions provide a starting point:

1. An application's config files live in a `config/` subdirectory of its app folder.
2. A config file normally shares the executable's name: for an app named `hello`,
   the config file is `hello.yaml`.
3. The build system copies config files into the build directory, ready for use
   when running the app. Config generation can also be enabled when needed.
4. Applications using the loader find their config according to the
   [config resolution rules][config-resolution].
   You can also select a file explicitly with `--config FILE`.
5. In C++, the `NOM_YCONFIG` macro declares the mapping between YAML fields and a
   config structure. The loader reads the YAML and maps its values into that structure.

The diagram uses an app named `hello` and the `dev` build preset.

### Build and collection

```mermaid
flowchart LR
    subgraph app_folder["Application folder: apps/hello/"]
        sources["C++ source files<br/>main.cpp, ..."]
        subgraph config_folder["config/"]
            plain_source["hello.yaml<br/>Plain config"]
        end
    end

    builder["Builder<br/>nom_app(hello ...)"]
    sources --> builder
    plain_source --> builder

    subgraph collected["Collected configs<br/>build/dev/config/hello/"]
        plain_copy["hello.yaml"]
    end

    builder -->|Copy| plain_copy
    builder -->|Compile and link| executable["Application<br/>build/dev/bin/hello"]
```

`nom_app()` builds the application and collects its config files unchanged.

## Enabling configuration in your app

### 1. Define the config file

The following walkthrough uses
[config_workflow_example][workflow-example]. Use the same approach in your own app. Run
commands from the repository root; see [Build][build] for initial setup.

Choose the parameters your app needs and put them in a YAML file inside the app's
`config/` folder. Name the file after the executable: an app named `hello` normally
uses `config/hello.yaml`.

For `config_workflow_example`, the file is
[apps/config_workflow_example/config/config_workflow_example.yaml][config-workflow-example]:

```yaml
endpoint: https://example.test/feed
timeout_s: 10
enabled: true
```

These settings describe the connection endpoint, timeout, and whether the feature
is enabled. You can edit this file directly; generation is not needed to load it.

### 2. Build and select the config

For an app declared with `nom_app()`, the build system automatically copies the
adjacent `config/` folder into the build directory. The app declaration also links
the configuration library:

```cmake
nom_app(config_workflow_example IMPORT_STD SOURCES main.cpp DEPS nom::yaml_config)
```

Build the example:

```bash
cmake --preset dev
cmake --build --preset dev --target config_workflow_example
```

The resulting locations are:

| Item | Path |
|---|---|
| Executable | `build/dev/bin/config_workflow_example` |
| Collected config | `build/dev/config/config_workflow_example/config_workflow_example.yaml` |

The collected file is a copy; edit the source file and rebuild to refresh it.
To select that file when starting the app, pass its path explicitly:

```bash
build/dev/bin/config_workflow_example \
    --config build/dev/config/config_workflow_example/config_workflow_example.yaml
```

For automatic lookup by executable name, point `NOM_CONFIG_DIR` at the collected
config directory:

```bash
NOM_CONFIG_DIR="$PWD/build/dev/config" build/dev/bin/config_workflow_example
```

For an executable named `<app>`, the loader looks for `<app>.yaml`, then
`<app>/<app>.yaml`, within each search directory. Collection does not itself add
the build directory to the runtime search path. An explicit `--config FILE`
takes precedence over environment settings; see the
[config resolution rules][config-resolution]
for the full lookup order. The
[Bash helpers][config-search]
provide `cfg_set`, `cfg_add`, `cfg_print`, and `cfg_clear` for managing search
directories in your shell.

Both commands above load the same file. The example prints the selected path and
`Application initialized; timeout: 10 seconds`. It simulates startup without
connecting to the endpoint.

### 3. Map and use the config in C++

Define a C++ structure for the settings and use `NOM_YCONFIG` to map its members to
YAML keys. In the example, this declaration lives in
`../../apps/config_workflow_example/main.cpp`:

```cpp
#include <yaml_config/config.h>

import std;
import nom.yaml_config;

namespace example
{
    using namespace nom::cfg_types;

    struct app_config
    {
        cfg_defaulted<cfg_string> endpoint{"https://example.test/feed"};
        cfg_defaulted<cfg_int> timeout_s{10};
        cfg_defaulted<cfg_bool> enabled{true};
        cfg_optional<cfg_string> interface_name;

        std::expected<void, std::string> validate() const
        {
            if (endpoint->empty() || *timeout_s <= 0)
            {
                return std::unexpected("endpoint must be nonempty and timeout_s must be positive");
            }
            return {};
        }
    };

    NOM_YCONFIG(app_config, endpoint, timeout_s, enabled, interface_name)
}
```

The YAML keys match the member names. `cfg_defaulted` keeps the C++ default when
a key is absent; `cfg_optional` allows `interface_name` to be absent. The
`validate()` function checks the application's rules after mapping.

Inside `main()`, parse the config arguments and load the typed configuration:

```cpp
const auto arguments = nom::ycfg::parse_config_arguments(argc, argv, NOM_CONFIG_KEY_VALUE);
const auto loaded = nom::ycfg::load_config<example::app_config>(arguments.options);
const auto& config = loaded.value;
```

Use `config` to initialize the application's components. For example,
`*config.timeout_s` contains the timeout from YAML, and `*config.endpoint` contains
the endpoint. `loaded.location` identifies the selected config source and path.
The `../../apps/config_workflow_example/main.cpp` also handles
unexpected arguments, reports loading errors, and exits before initialization
when `--check-config` is requested.

You can validate the config and try a runtime override with:

```bash
build/dev/bin/config_workflow_example \
    --config build/dev/config/config_workflow_example/config_workflow_example.yaml \
    --set /timeout_s=20 --check-config
```

This reports the config lookup and final YAML without starting the application.
Use `--check-config=view` for YAML only, or `--check-config=silent` for just `OK`.
A timeout of `0` fails
validation. Overrides apply to this invocation and do not change the YAML file.
See [YAML/C++ mapping][mapping] for required fields,
nested structures, and supported types, and
[application integration][application-integration]
for the loading API.

## Advanced use : Structured configs and variants

As configurations grow, **structured configs** let you break a larger
configuration into parts according to their use or meaning. The **ycfg** language
supports this through inheritance, imports, and overrides. Its Python generator
resolves those instructions into ordinary application YAML that the same C++
loader can use.

For example, you can organize connection and logging parameters separately, or
derive development and production variants from a base config. Start with the
[ycfg language guide][ycfg], then see
[config generation][generation] for the Python tool and
[build integration][build-integration] for generating
configs through CMake. The generator needs Python 3.11+ and PyYAML 6.0.3.

### Config generation

Generation is registered with `nom_ycfg_generate()` and can run on demand or
with the app build. This diagram shows a `prod` config generated from files
collected in the `dev` build:

```mermaid
flowchart LR
    subgraph collected["Collected configs<br/>build/dev/config/hello/"]
        plain_copy["hello.yaml<br/>Plain config"]
        ycfg_copy["hello_ycfg.yaml<br/>ycfg source"]
    end

    generator["Config generator<br/>ycfggen.py"]
    ycfg_copy --> generator
    plain_copy -->|If imported by ycfg| generator
    generator --> generated["Generated config<br/>build/dev/genconfig/prod/hello.yaml"]
```

At startup, the application can load either the collected plain config or a
generated config.

[config-resolution]: app_config_binding.md#config-resolution
[workflow-example]: ../../apps/config_workflow_example/README.md
[build]: ../../README.md#build
[config-workflow-example]: ../../apps/config_workflow_example/config/config_workflow_example.yaml
[config-search]: app_config_binding.md#selecting-search-directories-in-bash
[mapping]: yaml_cpp_mapping.md
[application-integration]: app_config_binding.md#application-integration
[ycfg]: ycfg.md
[generation]: config_generation.md
[build-integration]: build_system_integration.md
