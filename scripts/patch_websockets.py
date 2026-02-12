"""
ArduinoWebsockets library patch script for PlatformIO.

Patches ArduinoWebsockets v0.5.4 to add setInsecure() support for ESP32.
Without this patch, SSL connections fail when no CA certificate is specified.

This script runs at SCons configuration time (before library compilation),
so patches are applied in a single `pio run`.

See docs/PATCH_INSTRUCTIONS.md for details.
"""

import os
import re

Import("env")


def _normalize_whitespace(text):
    """Normalize trailing whitespace on each line for reliable matching."""
    return "\n".join(line.rstrip() for line in text.split("\n"))


def patch_websockets_client(libdeps_dir):
    """Add setInsecure() call in the ESP32 SSL block of websockets_client.cpp."""
    filepath = os.path.join(
        libdeps_dir,
        "ArduinoWebsockets",
        "src",
        "websockets_client.cpp",
    )
    if not os.path.exists(filepath):
        print("  [SKIP] websockets_client.cpp not found")
        return False

    with open(filepath, "r") as f:
        raw = f.read()

    content = _normalize_whitespace(raw)

    # Check if already patched: setInsecure() must exist in the ESP32 block
    if re.search(r"#elif defined\(ESP32\).*?client->setInsecure\(\)", content, re.DOTALL):
        print("  [OK] websockets_client.cpp already patched")
        return True

    old = (
        "    #elif defined(ESP32)\n"
        "        if(this->_optional_ssl_ca_cert) {\n"
        "            client->setCACert(this->_optional_ssl_ca_cert);\n"
        "        }"
    )
    new = (
        "    #elif defined(ESP32)\n"
        "        if(this->_optional_ssl_ca_cert) {\n"
        "            client->setCACert(this->_optional_ssl_ca_cert);\n"
        "        } else {\n"
        "            client->setInsecure();\n"
        "        }"
    )

    if old not in content:
        print("  [WARN] Expected code block not found in websockets_client.cpp")
        print("         Manual patching may be required. See docs/PATCH_INSTRUCTIONS.md")
        return False

    content = content.replace(old, new)
    with open(filepath, "w") as f:
        f.write(content)
    print("  [PATCHED] websockets_client.cpp")
    return True


def patch_esp32_tcp_hpp(libdeps_dir):
    """Add setInsecure() method to SecuredEsp32TcpClient class."""
    filepath = os.path.join(
        libdeps_dir,
        "ArduinoWebsockets",
        "src",
        "tiny_websockets",
        "network",
        "esp32",
        "esp32_tcp.hpp",
    )
    if not os.path.exists(filepath):
        print("  [SKIP] esp32_tcp.hpp not found")
        return False

    with open(filepath, "r") as f:
        raw = f.read()

    content = _normalize_whitespace(raw)

    if "void setInsecure()" in content:
        print("  [OK] esp32_tcp.hpp already patched")
        return True

    old = (
        "    void setPrivateKey(const char* private_key) {\n"
        "      this->client.setPrivateKey(private_key);\n"
        "    }\n"
        "  };"
    )
    new = (
        "    void setPrivateKey(const char* private_key) {\n"
        "      this->client.setPrivateKey(private_key);\n"
        "    }\n"
        "\n"
        "    void setInsecure() {\n"
        "      this->client.setInsecure();\n"
        "    }\n"
        "  };"
    )

    if old not in content:
        print("  [WARN] Expected code block not found in esp32_tcp.hpp")
        print("         Manual patching may be required. See docs/PATCH_INSTRUCTIONS.md")
        return False

    content = content.replace(old, new)
    with open(filepath, "w") as f:
        f.write(content)
    print("  [PATCHED] esp32_tcp.hpp")
    return True


def apply_patches(env):
    """Apply all ArduinoWebsockets patches."""
    libdeps_dir = env.subst("$PROJECT_LIBDEPS_DIR/$PIOENV")

    ws_dir = os.path.join(libdeps_dir, "ArduinoWebsockets")
    if not os.path.exists(ws_dir):
        print("ArduinoWebsockets not yet installed, skipping patch")
        return

    print("Applying ArduinoWebsockets patches...")
    patch_websockets_client(libdeps_dir)
    patch_esp32_tcp_hpp(libdeps_dir)


# Run immediately at script load time (before library compilation)
apply_patches(env)
