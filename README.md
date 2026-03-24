# Easeweb - Accessible C++ WebView2 Browser

A lightweight, accessible web browser built with C++ and Microsoft WebView2, featuring comprehensive Text-to-Speech and Speech-to-Text capabilities for visually impaired users.

## Prerequisites

- Visual Studio 2019 or 2022 with "Desktop development with C++" workload
- Windows 10/11
- WebView2 Runtime (usually pre-installed on Windows 11)
- Working audio output device (speakers/headphones)
- Microphone (for voice commands)

## Building

### Option 1: Using Visual Studio directly

1. Open `SimpleBrowser.sln` in Visual Studio
2. Ensure WebView2 SDK is installed via NuGet Package Manager:
   - Right-click on project → Manage NuGet Packages
   - Verify "Microsoft.Web.WebView2" is installed
3. Build the solution (F7)
4. Run the application (F5)

### Option 2: Using CMake

```bash
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

## Features

### Core Browser Features
- Modern web browsing with WebView2
- URL navigation with autocomplete
- Forward/Back navigation
- Bookmark management
- Browsing history
- Speed dial homepage
- Dark theme interface
- Responsive design

### Accessibility Features ♿
- **Text-to-Speech (TTS)**
  - Automatic page load announcements
  - Read page content on demand
  - Read URLs and titles
  - Toggle on/off support
  
- **Speech-to-Text (STT)**
  - Voice command navigation
  - Hands-free browser control
  - 10+ voice commands supported

- **Keyboard Shortcuts**
  - Ctrl+R: Read current page
  - Ctrl+T: Toggle TTS
  - Ctrl+U: Read URL
  - Ctrl+H: Accessibility help
  - Ctrl+Shift+V: Voice commands

See [ACCESSIBILITY.md](ACCESSIBILITY.md) for complete accessibility documentation.

## Usage

### Basic Navigation
1. Enter a URL in the address bar
2. Click "Go" or press Enter
3. Use Back/Forward buttons to navigate
4. Click star button (⭐) to bookmark pages
5. Click menu button (☰) to view history

### Accessibility Features
1. **Listen to pages**: Press Ctrl+R or wait for automatic announcements
2. **Voice commands**: Click microphone button (🎤) or press Ctrl+Shift+V
3. **Get help**: Press Ctrl+H anytime
4. **Toggle audio**: Click speaker button (🔊) or press Ctrl+T

### Voice Commands
When voice command mode is active (red microphone icon), say:
- "back" - Go to previous page
- "forward" - Go to next page
- "home" - Go to homepage
- "reload" - Refresh page
- "bookmark" - Save current page
- "history" - View history
- "read" - Read current page
- "help" - Get help
- "stop" - Exit voice mode

## File Structure

```
BrowserCpp/
├── main.cpp              # Main application code
├── SimpleBrowser.sln     # Visual Studio solution
├── SimpleBrowser.vcxproj # Project file
├── CMakeLists.txt        # CMake configuration
├── README.md             # This file
├── ACCESSIBILITY.md      # Detailed accessibility guide
├── packages.config       # NuGet packages
└── packages/             # Dependencies
    ├── Microsoft.Web.WebView2/
    └── Microsoft.Windows.ImplementationLibrary/
```

## Keyboard Shortcuts

| Shortcut | Action |
|----------|--------|
| Enter (in URL bar) | Navigate to URL |
| Ctrl+R | Read current page |
| Ctrl+T | Toggle Text-to-Speech |
| Ctrl+U | Read URL bar |
| Ctrl+H | Accessibility help |
| Ctrl+Shift+V | Voice command mode |
| Tab | Navigate UI elements |
| Arrow keys | Navigate suggestion list |

## Data Storage

The browser stores data in the following files (same directory as executable):
- `history.txt` - Browsing history (last 100 entries)
- `bookmarks.txt` - Saved bookmarks
- `speeddial.txt` - Speed dial shortcuts

## Troubleshooting

### Build Issues
- Ensure WebView2 SDK is installed via NuGet
- Check that Windows 10 SDK is installed in Visual Studio
- Verify C++ Desktop Development workload is installed

### Runtime Issues
- **TTS not working**: Check audio settings, verify drivers
- **Voice commands fail**: Check microphone permissions in Windows Settings
- **Pages not loading**: Verify internet connection and WebView2 Runtime installation

### WebView2 Runtime
If pages don't load, download and install WebView2 Runtime from:
https://developer.microsoft.com/microsoft-edge/webview2/

## System Requirements

- **OS**: Windows 10 (1803+) or Windows 11
- **RAM**: 4 GB minimum, 8 GB recommended
- **Disk**: 100 MB for application + cache space
- **Display**: 1024x768 minimum resolution
- **Audio**: Required for accessibility features
- **Microphone**: Required for voice commands

## Accessibility Standards

Easeweb aims to comply with:
- WCAG 2.1 Level AA
- Section 508
- Microsoft Accessibility Guidelines

## Credits

Built with:
- Microsoft WebView2
- Windows Speech API (SAPI)
- Microsoft WIL (Windows Implementation Libraries)

## License

See LICENSE file for details.

## Contributing

Feedback and contributions welcome! Please report accessibility issues or suggestions through GitHub Issues.
