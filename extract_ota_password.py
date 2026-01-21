#!/usr/bin/env python3
"""
Extract OTA password from secret.h for PlatformIO
"""
import re

def extract_ota_password():
    try:
        with open('include/secret.h', 'r') as f:
            content = f.read()
            # Find OTA_PASSWORD definition
            match = re.search(r'#define\s+OTA_PASSWORD\s+"([^"]+)"', content)
            if match:
                return match.group(1)
    except FileNotFoundError:
        print("Warning: include/secret.h not found")
        return None
    return None

# For PlatformIO scripting
Import("env")

password = extract_ota_password()
if password:
    env.Replace(
        UPLOAD_FLAGS=[
            "--auth=" + password
        ]
    )
    print(f"✓ OTA password loaded from secret.h")
else:
    print("⚠ Could not load OTA password from secret.h")
