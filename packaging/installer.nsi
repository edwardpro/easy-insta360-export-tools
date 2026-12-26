; SPDX-License-Identifier: GPL-3.0-or-later
; NSIS installer for xInstaEasyExport (Windows). Built by scripts/package_win.ps1 when makensis is present.
!ifndef SRCDIR
  !define SRCDIR "..\build-win\Release"
!endif
!ifndef OUTDIR
  !define OUTDIR "..\dist"
!endif

Name "xInstaEasyExport"
OutFile "${OUTDIR}\xInstaEasyExport-windows-x64-setup.exe"
InstallDir "$PROGRAMFILES64\xInstaEasyExport"
RequestExecutionLevel admin
Unicode true

Page directory
Page instfiles
UninstPage uninstConfirm
UninstPage instfiles

Section "Install"
  SetOutPath "$INSTDIR"
  File /r "${SRCDIR}\*.*"
  CreateShortcut "$SMPROGRAMS\xInstaEasyExport.lnk" "$INSTDIR\xInstaEasyExport.exe"
  CreateShortcut "$DESKTOP\xInstaEasyExport.lnk" "$INSTDIR\xInstaEasyExport.exe"
  WriteUninstaller "$INSTDIR\uninstall.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\xInstaEasyExport" "DisplayName" "xInstaEasyExport"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\xInstaEasyExport" "UninstallString" "$\"$INSTDIR\uninstall.exe$\""
SectionEnd

Section "Uninstall"
  Delete "$SMPROGRAMS\xInstaEasyExport.lnk"
  Delete "$DESKTOP\xInstaEasyExport.lnk"
  RMDir /r "$INSTDIR"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\xInstaEasyExport"
SectionEnd