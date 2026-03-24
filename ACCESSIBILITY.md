# Easeweb Accessibility Features

## Overview
Easeweb now includes comprehensive accessibility features designed for visually impaired users, featuring Text-to-Speech (TTS) and Speech-to-Text (STT) capabilities powered by Windows Speech API (SAPI).

## Text-to-Speech (TTS) Features

### Automatic Announcements
- **Startup**: Browser announces "Easeweb browser ready" when launched
- **Page Navigation**: Automatically announces page titles when pages finish loading
- **Voice Feedback**: Confirms actions like bookmarking, navigation, etc.

### Manual Reading Functions
- **Read Current Page**: Reads the page title and first 500 characters of content
- **Read URL**: Announces the current URL in the address bar
- **Read Page Title**: Announces just the current page title

### TTS Controls
- **Toggle On/Off**: Enable or disable TTS at any time
- **Interrupt Speaking**: New announcements can interrupt current speech
- **Adjustable**: Set at 100% volume and normal speed by default

## Speech-to-Text (STT) Features

### Voice Commands
When voice command mode is activated, you can speak the following commands:

| Command | Action |
|---------|--------|
| **back** | Navigate to previous page |
| **forward** | Navigate to next page |
| **home** | Go to landing page |
| **reload** / **refresh** | Reload current page |
| **bookmark** | Bookmark current page |
| **history** | Show browsing history |
| **read** | Read current page content |
| **stop** | Deactivate voice commands |
| **help** | Read accessibility help |

### Voice Command Activation
- Click the microphone button (🎤)
- Or press **Ctrl+Shift+V**
- The microphone icon turns red (🔴) when listening
- Say "stop" or press **Ctrl+Shift+V** again to deactivate

## Keyboard Shortcuts

| Shortcut | Function |
|----------|----------|
| **Ctrl+R** | Read current page content |
| **Ctrl+T** | Toggle Text-to-Speech on/off |
| **Ctrl+U** | Read the URL bar content |
| **Ctrl+H** | Read accessibility help |
| **Ctrl+Shift+V** | Start/stop voice command mode |

## UI Controls

### Accessibility Buttons (Second Row)
Two new buttons are added below the navigation bar:

1. **Speaker Button (🔊)**: Toggle TTS on/off
   - Located at left side of second row
   - Provides instant audio feedback
   
2. **Microphone Button (🎤)**: Activate voice commands
   - Located next to speaker button
   - Changes to red circle (🔴) when listening
   - Click again or say "stop" to deactivate

## Usage Guide

### For First-Time Users

1. **Launch Easeweb**: You'll hear "Easeweb browser ready. Press Control H for help."

2. **Get Help**: Press **Ctrl+H** to hear all available commands and shortcuts

3. **Navigate Web Pages**: 
   - Type URL or use speed dial links
   - Each page load will be announced
   - Press **Ctrl+R** to hear page content

4. **Use Voice Commands**:
   - Press **Ctrl+Shift+V** or click microphone button
   - Wait for "Voice command mode activated" announcement
   - Speak your command clearly
   - Say "stop" when done

### Tips for Best Experience

1. **Audio Clarity**: 
   - Use headphones or speakers with good audio quality
   - Ensure microphone is properly configured in Windows

2. **Voice Recognition**:
   - Speak clearly and at normal pace
   - Allow brief pause after activation before speaking
   - Commands are case-insensitive

3. **TTS Management**:
   - Use **Ctrl+T** to quickly toggle TTS if needed
   - TTS can be interrupted by new announcements
   - Disable TTS when unnecessary to reduce audio clutter

4. **Keyboard Navigation**:
   - All features are accessible via keyboard
   - Tab through interface elements
   - Use standard browser shortcuts (Alt+D for address bar, etc.)

## Technical Details

### Technologies Used
- **Windows Speech API (SAPI)** for TTS and STT
- **ISpVoice** interface for text-to-speech
- **ISpRecognizer** interface for speech recognition
- **COM** (Component Object Model) for Windows integration

### System Requirements
- Windows 10 or later
- Working audio output device (speakers/headphones)
- Microphone required for voice commands
- Windows Speech Recognition enabled

### Configuration
- TTS is enabled by default at startup
- Voice volume: 100% (maximum)
- Speech rate: 0 (normal speed)
- Language: System default

## Troubleshooting

### TTS Not Working
1. Check if sound is muted
2. Verify audio drivers are installed
3. Try toggling TTS off and on (**Ctrl+T** twice)
4. Restart the browser

### Voice Commands Not Recognized
1. Check microphone permissions in Windows Settings
2. Test microphone in Windows Speech Recognition
3. Speak closer to microphone
4. Ensure voice command mode is active (red microphone icon)
5. Try speaking more clearly or slowly

### No Audio on Startup
1. Wait a few seconds for initialization
2. Press **Ctrl+H** to test if TTS is working
3. Check Windows Audio Mixer

## Future Enhancements

Potential features for future versions:
- Screen reader compatibility (JAWS, NVDA)
- Customizable voice speed and volume
- Multiple language support
- Voice-based URL dictation
- Form field reading and voice input
- Customizable voice commands
- Audio ducking for better clarity
- Haptic feedback integration

## Accessibility Standards

Easeweb aims to comply with:
- WCAG 2.1 Level AA guidelines
- Section 508 accessibility standards
- Microsoft Accessibility guidelines

## Feedback

We welcome feedback on accessibility features. Users experiencing difficulties or having suggestions can report issues through:
- GitHub Issues (if project is on GitHub)
- Direct developer contact

## Credits

Accessibility implementation uses:
- Microsoft Speech API (SAPI)
- Windows Speech Recognition
- WebView2 for web rendering
- Standard Windows UI components

---

**Version**: 1.0  
**Last Updated**: February 2026  
**Maintained by**: Easeweb Development Team
