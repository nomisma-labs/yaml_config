// SPDX-FileCopyrightText: 2026 Alexey Tkachenko
// SPDX-License-Identifier: MIT

#include <yaml_config/config.h>

#include <catch2/catch_test_macros.hpp>

import std;
import nom.yaml_config;

namespace config_path_test
{
    struct capture_config
    {
        nom::config_path destination;
    };

    NOM_YCONFIG(capture_config, destination)
} // namespace config_path_test

TEST_CASE("YAML path fields use the C++ home-prefix expansion")
{
    const nom::config_path expected{"~/feeds/../books"};
    const auto input = nom::ycfg::parse_config("destination: '~/feeds/../books'");
    const auto config = input.get_value<config_path_test::capture_config>();
    REQUIRE(config.destination.path == expected.path);
    const fkyaml::node written = config;
    REQUIRE(written.at("destination").as_str() == expected.path);
}

TEST_CASE("A non-string YAML value leaves an existing configuration path intact")
{
    nom::config_path path{"capture/original.gz"};
    const fkyaml::node invalid(17);
    REQUIRE_THROWS_AS(invalid.get_value_inplace(path), fkyaml::type_error);
    REQUIRE(path.path == "capture/original.gz");
}
