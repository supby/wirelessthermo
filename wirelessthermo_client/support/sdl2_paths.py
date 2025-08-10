#!/usr/bin/env python3
"""
SDL2 Path Configuration Helper for LVGL Simulator
This script helps configure SDL2 paths for different operating systems
"""

import os
import sys
import subprocess
import platform

def find_sdl2_paths():
    """Find SDL2 installation paths on the system"""
    system = platform.system().lower()
    paths = {
        'include_paths': [],
        'lib_paths': [],
        'libs': ['SDL2', 'SDL2main']
    }
    
    if system == 'linux':
        # Common SDL2 paths on Linux
        common_include_paths = [
            '/usr/include/SDL2',
            '/usr/local/include/SDL2',
            '/opt/homebrew/include/SDL2',  # For ARM Macs running Linux
            '/usr/include',
            '/usr/local/include'
        ]
        
        common_lib_paths = [
            '/usr/lib',
            '/usr/local/lib',
            '/usr/lib/x86_64-linux-gnu',
            '/usr/lib/aarch64-linux-gnu',
            '/opt/homebrew/lib'
        ]
        
        # Try to use pkg-config first
        try:
            # Get include paths
            result = subprocess.run(['pkg-config', '--cflags', 'sdl2'], 
                                  capture_output=True, text=True, check=True)
            include_flags = result.stdout.strip().split()
            for flag in include_flags:
                if flag.startswith('-I'):
                    paths['include_paths'].append(flag[2:])
            
            # Get library paths and libs
            result = subprocess.run(['pkg-config', '--libs', 'sdl2'], 
                                  capture_output=True, text=True, check=True)
            lib_flags = result.stdout.strip().split()
            for flag in lib_flags:
                if flag.startswith('-L'):
                    paths['lib_paths'].append(flag[2:])
                elif flag.startswith('-l') and flag != '-lSDL2' and flag != '-lSDL2main':
                    paths['libs'].append(flag[2:])
                    
        except (subprocess.CalledProcessError, FileNotFoundError):
            print("pkg-config not found or SDL2 not installed via pkg-config")
            print("Falling back to common paths...")
            
            # Fallback to common paths
            for path in common_include_paths:
                if os.path.exists(path):
                    paths['include_paths'].append(path)
            
            for path in common_lib_paths:
                if os.path.exists(path):
                    paths['lib_paths'].append(path)
    
    elif system == 'darwin':  # macOS
        # Try Homebrew first
        try:
            result = subprocess.run(['brew', '--prefix', 'sdl2'], 
                                  capture_output=True, text=True, check=True)
            brew_prefix = result.stdout.strip()
            paths['include_paths'].append(f"{brew_prefix}/include/SDL2")
            paths['lib_paths'].append(f"{brew_prefix}/lib")
        except (subprocess.CalledProcessError, FileNotFoundError):
            # Fallback paths for macOS
            common_paths = [
                '/opt/homebrew',  # ARM Mac
                '/usr/local',     # Intel Mac
                '/opt/local'      # MacPorts
            ]
            for base in common_paths:
                inc_path = f"{base}/include/SDL2"
                lib_path = f"{base}/lib"
                if os.path.exists(inc_path):
                    paths['include_paths'].append(inc_path)
                if os.path.exists(lib_path):
                    paths['lib_paths'].append(lib_path)
    
    elif system == 'windows':
        # Windows paths (if using MSYS2, vcpkg, etc.)
        common_bases = [
            'C:/msys64/mingw64',
            'C:/vcpkg/installed/x64-windows',
            'C:/SDL2'
        ]
        for base in common_bases:
            inc_path = f"{base}/include/SDL2"
            lib_path = f"{base}/lib"
            if os.path.exists(inc_path):
                paths['include_paths'].append(inc_path)
            if os.path.exists(lib_path):
                paths['lib_paths'].append(lib_path)
    
    return paths

def generate_platformio_flags(paths):
    """Generate PlatformIO build flags from SDL2 paths"""
    flags = []
    
    # Add include paths
    for path in paths['include_paths']:
        flags.append(f'-I"{path}"')
    
    # Add library paths
    for path in paths['lib_paths']:
        flags.append(f'-L"{path}"')
    
    # Add libraries
    for lib in paths['libs']:
        flags.append(f'-l{lib}')
    
    return flags

def main():
    print("SDL2 Path Configuration Helper")
    print("=" * 40)
    
    paths = find_sdl2_paths()
    
    print(f"System: {platform.system()}")
    print(f"Architecture: {platform.machine()}")
    print()
    
    print("Found SDL2 paths:")
    print("Include paths:")
    for path in paths['include_paths']:
        exists = "✓" if os.path.exists(path) else "✗"
        print(f"  {exists} {path}")
    
    print("Library paths:")
    for path in paths['lib_paths']:
        exists = "✓" if os.path.exists(path) else "✗"
        print(f"  {exists} {path}")
    
    print("Libraries:")
    for lib in paths['libs']:
        print(f"  - {lib}")
    
    print()
    print("PlatformIO build flags:")
    flags = generate_platformio_flags(paths)
    for flag in flags:
        print(f"  {flag}")
    
    print()
    print("Add these flags to your platformio.ini [env:simulator] section:")
    print("build_flags = ")
    for flag in flags:
        print(f"    {flag}")

if __name__ == '__main__':
    main()
