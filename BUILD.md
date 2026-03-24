# Building Easeweb with Accessibility Features

## Quick Start - Visual Studio

### Method 1: Using Visual Studio GUI (Recommended)

1. Open `SimpleBrowser.sln` in Visual Studio 2019/2022
2. Make sure the configuration is set to:
   - **Configuration**: Debug or Release
   - **Platform**: x64
3. Press **F7** or **Ctrl+Shift+B** to build
4. Press **F5** to run with debugging or **Ctrl+F5** to run without debugging

### Method 2: Using Developer Command Prompt

1. Open **Developer Command Prompt for VS 2022** (or VS 2019)
   - Search for it in Start Menu
   - Or launch from: Visual Studio 2022 → Tools → Command Line → Developer Command Prompt

2. Navigate to project directory:
   ```cmd
   cd "c:\Users\darsh\OneDrive\Desktop\BrowserCpp"
   ```

3. Build the project:
   ```cmd
   msbuild SimpleBrowser.sln /p:Configuration=Debug /p:Platform=x64
   ```

4. Run the executable:
   ```cmd
   .\x64\Debug\SimpleBrowser.exe
   ```

### Method 3: Using PowerShell with VS Tools

```powershell
# Import Visual Studio tools
& "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\Launch-VsDevShell.ps1"

# Build the project
cd "c:\Users\darsh\OneDrive\Desktop\BrowserCpp"
msbuild SimpleBrowser.sln /p:Configuration=Debug /p:Platform=x64

# Run
.\x64\Debug\SimpleBrowser.exe
```

## Build Configurations

### Debug Build
- Includes debugging symbols
- Larger executable size
- Slower performance
- Better for development

```cmd
msbuild SimpleBrowser.sln /p:Configuration=Debug /p:Platform=x64
```

### Release Build
- Optimized code
- Smaller executable size
- Better performance
- Ready for distribution

```cmd
msbuild SimpleBrowser.sln /p:Configuration=Release /p:Platform=x64
```

## Platform Targets

- **x64**: 64-bit Windows (recommended)
- **x86**: 32-bit Windows (if needed)
- **ARM64**: ARM-based Windows devices

## Build Output Locations

After successful build, executables will be in:

- Debug x64: `x64\Debug\SimpleBrowser.exe`
- Release x64: `x64\Release\SimpleBrowser.exe`
- Debug x86: `Debug\SimpleBrowser.exe`
- Release x86: `Release\SimpleBrowser.exe`

## Required Dependencies

The project automatically downloads these via NuGet:

1. **Microsoft.Web.WebView2** (v1.0.2792.45)
   - WebView2 SDK for browser functionality
   
2. **Microsoft.Windows.ImplementationLibrary** (v1.0.240803.1)
   - Helper library for Windows development

If NuGet packages are not restored:
```cmd
nuget restore SimpleBrowser.sln
```

Or in Visual Studio:
- Right-click solution → Restore NuGet Packages

## Troubleshooting Build Issues

### Issue: "Cannot find WebView2.h"

**Solution**: Restore NuGet packages
In Visual Studio:
1. Tools → NuGet Package Manager → Package Manager Console
2. Run: `Update-Package -reinstall`

Or use command line:
```cmd
nuget restore SimpleBrowser.sln
```

### Issue: "Cannot open source file sapi.h"

**Solution**: Install Windows 10 SDK
1. Open Visual Studio Installer
2. Modify your Visual Studio installation
3. Under "Individual components", search for "Windows 10 SDK"
4. Install the latest version (10.0.19041.0 or newer)

### Issue: "LNK1104: cannot open file 'sapi.lib'"

**Solution**: Same as above - install Windows 10 SDK with Speech components

### Issue: Build succeeds but executable doesn't run

**Solution**: Install WebView2 Runtime
- Download from: https://go.microsoft.com/fwlink/p/?LinkId=2124703
- Or use Edge-based runtime (Windows 11 has this built-in)

### Issue: "MSBuild not recognized"

**Solution**: Use Developer Command Prompt or import VS tools:

PowerShell:
```powershell
& "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\Launch-VsDevShell.ps1"
```

CMD:
```cmd
"C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat"
```

### Issue: Speech APIs not working at runtime

**Solution**: 
1. Ensure Windows Speech Recognition is installed
2. Go to: Settings → Time & Language → Speech
3. Enable speech recognition
4. Download language pack if needed

## Testing the Build

After building, test the accessibility features:

1. **Launch**: You should hear "Easeweb browser ready"
2. **Press Ctrl+H**: Should announce help information
3. **Click speaker button**: Should toggle TTS
4. **Click microphone button**: Should activate voice commands

If you don't hear audio:
- Check Windows volume settings
- Verify audio drivers are installed
- Try pressing **Ctrl+T** twice to toggle TTS

## CMake Build (Alternative)

If you prefer CMake:

```bash
# Configure
cmake -B build -G "Visual Studio 17 2022" -A x64

# Build
cmake --build build --config Release

# Run
.\build\Release\SimpleBrowser.exe
```

## Clean Build

If you encounter issues, try a clean build:

Visual Studio:
- Build → Clean Solution
- Build → Rebuild Solution

Command line:
```cmd
msbuild SimpleBrowser.sln /t:Clean /p:Configuration=Debug /p:Platform=x64
msbuild SimpleBrowser.sln /t:Build /p:Configuration=Debug /p:Platform=x64
```

## Distribution

To distribute your built browser:

1. Build in Release mode
2. Copy these files:
   - `SimpleBrowser.exe`
   - `WebView2Loader.dll` (from build output)
   - Any required Visual C++ redistributables

3. Users must have:
   - Windows 10/11
   - WebView2 Runtime (auto-installs on first run or pre-bundle it)
   - Audio device for accessibility features

## Performance Tips

- **Release builds** are ~10x faster than Debug
- **x64 builds** perform better on 64-bit systems
- Enable **whole program optimization** in Release mode for smaller binaries

## Getting Help

If build issues persist:
1. Check Visual Studio version (2019+ required)
2. Verify Windows 10 SDK is installed
3. Ensure C++ Desktop Development workload is installed
4. Try creating a new project and importing the code
5. Check the Visual Studio Output window for detailed error messages

---

**Last Updated**: February 2026
**Tested With**: Visual Studio 2022, Windows 11
