# Accessibility Testing Checklist

Use this checklist to verify all accessibility features are working correctly after building Easeweb.

## 🔧 Pre-Testing Setup

### System Requirements
- [ ] Windows 10 (1803+) or Windows 11
- [ ] Audio output device connected and working
- [ ] Microphone connected (for voice commands)
- [ ] WebView2 Runtime installed
- [ ] Windows Speech Recognition enabled

### Audio Setup
- [ ] System volume is at audible level (50-75%)
- [ ] Speakers/headphones are working
- [ ] Microphone is selected in Windows Sound Settings
- [ ] Microphone permissions granted to applications

### Build Verification
- [ ] Project built successfully (no errors)
- [ ] SimpleBrowser.exe is in output folder
- [ ] Required DLLs are present (WebView2Loader.dll)
- [ ] Data files can be created (history.txt, bookmarks.txt, speeddial.txt)

---

## 🎯 Core Functionality Tests

### 1. Application Launch
- [ ] Application starts without errors
- [ ] Main window displays with dark theme
- [ ] All buttons are visible (Back, Forward, Reload, Go, Bookmark, History, TTS, Voice)
- [ ] URL bar is visible and editable
- [ ] **TTS Test**: Hear "Easeweb browser ready. Press Control H for help."

**If TTS not heard**:
- [ ] Wait 3-5 seconds for initialization
- [ ] Check system volume
- [ ] Press Ctrl+T twice to reset TTS
- [ ] Proceed with visual testing

---

## 🔊 Text-to-Speech (TTS) Tests

### 2. TTS Toggle
- [ ] Press **Ctrl+T** → Hear "Text to speech disabled"
- [ ] Press **Ctrl+T** again → Hear "Text to speech enabled"
- [ ] Click **speaker button (🔊)** → TTS toggles
- [ ] Visual confirmation (message box when disabled)

### 3. Help System
- [ ] Press **Ctrl+H**
- [ ] Hear complete help message (keyboard shortcuts, voice commands, buttons)
- [ ] Message box appears with accessibility help
- [ ] Both audio and visual help provided

### 4. URL Reading
- [ ] Type "google.com" in URL bar (don't press Enter)
- [ ] Press **Ctrl+U**
- [ ] Hear "URL: google.com"
- [ ] Clear URL bar
- [ ] Press **Ctrl+U**
- [ ] Hear "URL bar is empty"

### 5. Page Navigation Announcements
- [ ] Navigate to https://www.wikipedia.org (press Enter)
- [ ] Hear "Page loaded: Wikipedia" (or similar)
- [ ] Navigate to https://www.github.com
- [ ] Hear "Page loaded: GitHub" (or similar)
- [ ] Each navigation announces page title

### 6. Page Content Reading
- [ ] Navigate to any website
- [ ] Press **Ctrl+R**
- [ ] Hear page title first
- [ ] Then hear first ~500 characters of page content
- [ ] Content is clear and understandable
- [ ] No JSON artifacts or weird characters

### 7. Landing Page
- [ ] Click **Home button (⟳)** or press **Ctrl+Home**
- [ ] Landing page displays with speed dials
- [ ] Page title is announced if TTS enabled
- [ ] Visual layout looks correct

---

## 🎤 Speech-to-Text (Voice Command) Tests

### 8. Voice Command Activation
- [ ] Click **microphone button (🎤)**
- [ ] Hear "Voice command mode activated. Say: back, forward, home, reload, bookmark, history, or stop."
- [ ] Microphone icon changes to **red circle (🔴)**
- [ ] Alternative: Press **Ctrl+Shift+V** → Same result

### 9. Voice Command: Navigation
Before testing, navigate to a few pages to build history.

- [ ] Say **"back"** clearly
- [ ] Browser goes to previous page
- [ ] Hear "Going back" confirmation
- [ ] Say **"forward"**
- [ ] Browser goes forward
- [ ] Hear "Going forward" confirmation

### 10. Voice Command: Home
- [ ] Navigate to any website
- [ ] Say **"home"**
- [ ] Landing page loads
- [ ] Hear "Going home" confirmation

### 11. Voice Command: Reload
- [ ] On any page, say **"reload"** or **"refresh"**
- [ ] Page reloads
- [ ] Hear "Reloading page" confirmation

### 12. Voice Command: Bookmark
- [ ] Navigate to a website (e.g., https://www.wikipedia.org)
- [ ] Say **"bookmark"**
- [ ] Hear "Bookmark added" confirmation
- [ ] Verify bookmark saved (check landing page or history button)

### 13. Voice Command: History
- [ ] Say **"history"**
- [ ] History dialog appears
- [ ] Shows recent browsing history
- [ ] Can close dialog

### 14. Voice Command: Read
- [ ] On any page, say **"read"**
- [ ] Hear page title and content (same as Ctrl+R)

### 15. Voice Command: Help
- [ ] Say **"help"**
- [ ] Hear complete help message
- [ ] Same as pressing Ctrl+H

### 16. Voice Command: Stop
- [ ] While in voice command mode (red microphone)
- [ ] Say **"stop"**
- [ ] Hear "Voice command mode deactivated"
- [ ] Microphone icon returns to normal **🎤**
- [ ] Alternative: Press **Ctrl+Shift+V** → Same result

### 17. Voice Command: Error Handling
- [ ] Activate voice commands
- [ ] Say something unrecognized (e.g., "purple elephant")
- [ ] Hear "Command not recognized. Say help for available commands."

---

## ⌨️ Keyboard Shortcut Tests

### 18. All Shortcuts Work
Test each shortcut individually:

- [ ] **Ctrl+R** → Reads current page
- [ ] **Ctrl+T** → Toggles TTS
- [ ] **Ctrl+U** → Reads URL
- [ ] **Ctrl+H** → Shows help
- [ ] **Ctrl+Shift+V** → Toggles voice commands
- [ ] **Enter** (in URL bar) → Navigates
- [ ] **Escape** → Cancels (e.g., closes suggestion list)
- [ ] **Tab** → Moves focus through UI elements
- [ ] **Arrow Keys** → Navigate suggestion list

---

## 🖱️ Mouse/Button Tests

### 19. TTS Button
- [ ] Click speaker button **🔊**
- [ ] TTS toggles off (message box if disabled)
- [ ] Click again
- [ ] TTS toggles on (hear confirmation)
- [ ] Button responds visually (hover effects)

### 20. Voice Button
- [ ] Click microphone button **🎤**
- [ ] Voice mode activates (red icon, audio announcement)
- [ ] Click again
- [ ] Voice mode deactivates (normal icon, audio announcement)
- [ ] Button responds visually

### 21. Navigation Buttons
- [ ] Click **Back button (◀)** → Goes back
- [ ] Click **Forward button (▶)** → Goes forward
- [ ] Click **Reload button (⟳)** → Reloads page
- [ ] Click **Go button (→)** → Navigates to URL
- [ ] Click **Bookmark button (⭐)** → Bookmarks page
- [ ] Click **History button (☰)** → Shows history
- [ ] All buttons have hover effects

---

## 🧩 Integration Tests

### 22. Combined Keyboard + Voice
- [ ] Navigate with keyboard (type URL, press Enter)
- [ ] Activate voice with keyboard (Ctrl+Shift+V)
- [ ] Give voice command
- [ ] Read page with keyboard (Ctrl+R)
- [ ] No conflicts or errors

### 23. TTS + Voice Commands
- [ ] Enable TTS (Ctrl+T if disabled)
- [ ] Activate voice commands (Ctrl+Shift+V)
- [ ] Give command → Hear both activation and command feedback
- [ ] No audio conflicts or overlaps

### 24. Rapid Command Testing
- [ ] Press Ctrl+R multiple times quickly
- [ ] New speech interrupts old speech correctly
- [ ] No crashes or hangs
- [ ] Click TTS button rapidly
- [ ] Toggles reliably
- [ ] No crashes

### 25. Long Session Test
- [ ] Keep browser open for 5+ minutes
- [ ] Navigate multiple pages
- [ ] Use various TTS features
- [ ] Use voice commands multiple times
- [ ] No memory leaks or slowdowns
- [ ] All features still work

---

## 📁 Data Persistence Tests

### 26. History Persistence
- [ ] Navigate to several websites
- [ ] Close browser
- [ ] Reopen browser
- [ ] Check `history.txt` file exists
- [ ] Click History button → See previous session's history
- [ ] Verify landing page shows recent history

### 27. Bookmark Persistence
- [ ] Bookmark a few pages
- [ ] Close browser
- [ ] Reopen browser
- [ ] Check `bookmarks.txt` file exists
- [ ] Go to landing page → See bookmarks section
- [ ] Bookmarks are still there

### 28. Speed Dial Persistence
- [ ] View landing page speed dials
- [ ] Close browser
- [ ] Reopen browser
- [ ] Check `speeddial.txt` file exists
- [ ] Speed dials still present
- [ ] Can add new speed dial (use landing page "Add New")

---

## 🚨 Error Handling Tests

### 29. No Internet Connection
- [ ] Disconnect internet
- [ ] Try to navigate to a website
- [ ] Browser shows error page (WebView2 error)
- [ ] TTS still works
- [ ] Voice commands still work
- [ ] Landing page still works
- [ ] No crashes

### 30. Invalid URLs
- [ ] Type invalid URL: "not a url"
- [ ] Press Enter
- [ ] Browser attempts navigation (may redirect to search)
- [ ] No crash
- [ ] TTS still functional

### 31. No Microphone
- [ ] Unplug or disable microphone
- [ ] Activate voice commands (Ctrl+Shift+V or button)
- [ ] May show error or just not recognize commands
- [ ] Browser doesn't crash
- [ ] Can deactivate voice mode
- [ ] TTS still works

### 32. Audio Device Changes
- [ ] Start browser with audio working
- [ ] Disconnect/disable audio device
- [ ] Browser continues to work
- [ ] Reconnect audio
- [ ] TTS resumes working
- [ ] No crash or hang

---

## 🎨 UI/UX Tests

### 33. Window Resize
- [ ] Resize window to very small
- [ ] All buttons still visible or accessible
- [ ] URL bar adjusts appropriately
- [ ] TTS and Voice buttons remain visible
- [ ] Resize to large → Layout scales correctly

### 34. Dark Theme
- [ ] Verify dark theme throughout UI
- [ ] Buttons have dark background
- [ ] URL bar has dark background
- [ ] Text is light colored (readable)
- [ ] WebView2 content shows appropriately

### 35. Accessibility UX
- [ ] Tab navigation works through all elements
- [ ] Focus indicators visible
- [ ] Buttons respond to hover
- [ ] Audio feedback is clear and timely
- [ ] No confusing or ambiguous announcements

---

## 📊 Test Results Summary

### Total Tests: 35 sections
### Tests Passed: _____ / 35
### Tests Failed: _____
### Tests Skipped: _____

---

## 🐛 Bug Report Template

If any test fails, document it here:

**Test Number**: _____  
**Test Name**: _____________________________  
**Expected Result**: _____________________________  
**Actual Result**: _____________________________  
**Steps to Reproduce**:
1. _____________________________
2. _____________________________
3. _____________________________

**Error Messages**: _____________________________  
**Screenshots/Recordings**: _____________________________  
**System Info**:
- Windows Version: _____
- VS Version: _____
- Build Config: Debug/Release _____
- Audio Device: _____
- Microphone: _____

---

## ✅ Sign-Off

**Tested By**: _____________________________  
**Date**: _____________________________  
**Build Version**: _____________________________  
**Overall Status**: ⬜ Pass ⬜ Pass with Issues ⬜ Fail

**Additional Notes**:
_______________________________________________________________
_______________________________________________________________
_______________________________________________________________

---

## 🔄 Regression Testing

When making changes to the code, re-run these critical tests:

### Quick Smoke Test (5 min):
- [ ] Launch and hear startup message
- [ ] Navigate to a website
- [ ] Press Ctrl+R to read
- [ ] Activate voice commands
- [ ] Say "home"
- [ ] Press Ctrl+H for help

### Core Features (15 min):
- [ ] All TTS tests (#2-7)
- [ ] Voice command activation (#8)
- [ ] Three voice commands (#9, #10, #11)
- [ ] All keyboard shortcuts (#18)

### Full Test Suite (45-60 min):
- [ ] All 35 test sections

---

**Keep this checklist handy for each build iteration!**

**Version**: 1.0 | **Last Updated**: February 2026
