# This is the Dashboard for FRC team 11391

## Build Instructions

### Prerequisites

#### Linux

##### Debian and Ubuntu

``` Bash
sudo apt install build-essential cmake libraylib-dev gcc g++ git
```

##### Fedora and Red Hat Enterprise Linux

``` Bash
sudo dnf install make automake cmake raylib-devel gcc g++ git
```

#### Windows

We recommend using linux through wsl but if thats not an option building directly on windows is possible. You will need to install CMake, a C/C++ compiler, git, and raylib. And then following restarting the guide for Linux.

#### Apple

``` Bash
brew install make automake cmake raylib gcc pkg-config git
```

### WPILIB Install

Follow this for [wpilib install guide](https://docs.wpilib.org/en/stable/docs/zero-to-robot/step-2/wpilib-setup.html), then because wpilib is build for gradle and we use cmake. Manually extract the headers and shared objects.

#### Linux

``` Bash
case "$(uname -m)" in
  x86_64)  ARCH="x86-64" ;;
  aarch64|arm64) ARCH="arm64" ;;
  *)       ARCH="unknown" ;;
esac
mkdir -p ~/wpilib/2026/extracted/include
mkdir -p ~/wpilib/2026/extracted/linux/$ARCH/shared
find ~/wpilib/2026/maven/ -name "*-headers.zip" -exec unzip -n {} -d ~/wpilib/2026/extracted/include \;
find ~/wpilib/2026/maven/ -name "*linux$ARCH*.zip" -exec unzip -n {} -d ~/wpilib/2026/extracted \;
```

#### Windows

``` Powershell
$Arch = switch ([System.Runtime.InteropServices.RuntimeInformation]::OSArchitecture) {
    "X64"   { "x86-64" }
    "Arm64" { "arm64" }
    default { "unknown" }
}
mkdir "C:\Users\Public\wpilib\2026\extracted\include" -Force
mkdir "C:\Users\Public\wpilib\2026\extracted\windows\$Arch\shared" -Force
Get-ChildItem -Path "C:\Users\Public\wpilib\2026\maven" -Filter "*-headers.zip" -Recurse | ForEach-Object { Expand-Archive -LiteralPath $_.FullName -DestinationPath "C:\Users\Public\wpilib\2026\extracted\include" -ErrorAction SilentlyContinue }
Get-ChildItem -Path "C:\Users\Public\wpilib\2026\maven" -Filter "*windows$Arch*.zip" -Recurse | ForEach-Object { Expand-Archive -LiteralPath $_.FullName -DestinationPath "C:\Users\Public\wpilib\2026\extracted" -ErrorAction SilentlyContinue }
```
#### Apple

``` Bash
mkdir -p ~/wpilib/2026/extracted/include
mkdir -p ~/wpilib/2026/extracted/osx/universal/shared
find ~/wpilib/2026/maven/ -name "*-headers.zip" -exec unzip -n {} -d ~/wpilib/2026/extracted/include \;
find ~/wpilib/2026/maven/ -name "*osxuniversal*.zip" -exec unzip -n {} -d ~/wpilib/2026/extracted \;
```

### Building

``` Bash
git clone https://github.com/Hypatia11391/Dashboard.git
cd Dashboard
cmake -B build
cmake --build build # Optionally to use all your cores use Linux: -j$(nproc), Windows: -j $env:NUMBER_OF_PROCESSORS, Apple: j$(sysctl -n hw.logicalcpu)
```

