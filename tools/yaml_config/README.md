# yaml_config tools

Shared build and maintenance tools live in [tools/kit][kit].

| File | Purpose | Documentation |
|---|---|---|
| [config_path.sh][config-path] | Sourceable Bash commands for selecting config search directories. | [Bash setup and commands][config-search] |
| [ycfggen.py][ycfggen] | Command-line YAML config generator and metadata listing. | [Config generation][generation] |
| [ycfg.py][ycfg-engine] | Python engine that resolves ycfg sections into application YAML in memory. | [Python API][python-api] |
| [ycfg_build.py][ycfg-build] | Utility called by CMake to manage generation plans, output ownership, and successful build records. | [Build integration][build-integration] |

`yaml_codec.py` supplies the shared Python YAML value profile and deterministic writer.
`prepare_fkyaml.py` prepares the hash-guarded compatibility headers used by CMake;
see the [patch notes][pinned-compatibility-patch].

The Bash helper is shared unchanged with the other frameworks. The
[research probe][research] records the initial parser investigation. Install the generator dependency with
`python3 -m pip install -r tools/yaml_config/requirements.txt` in your Python
environment before running generator commands.

Run the generator from the repository root:

```bash
python3 tools/yaml_config/ycfggen.py --help
```

[kit]: ../kit/README.md
[config-path]: config_path.sh
[config-search]: ../../docs/yaml_config/app_config_binding.md#selecting-search-directories-in-bash
[ycfggen]: ycfggen.py
[generation]: ../../docs/yaml_config/config_generation.md
[ycfg-engine]: ycfg.py
[python-api]: ../../docs/yaml_config/config_generation.md#python-api
[ycfg-build]: ycfg_build.py
[build-integration]: ../../docs/yaml_config/build_system_integration.md
[pinned-compatibility-patch]: ../../docs/yaml_config/fkyaml_implementation.md#pinned-compatibility-patch
[research]: research/README.md
