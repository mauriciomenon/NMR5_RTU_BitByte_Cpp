; NMR5 RTU BitByte (C++) installer. scripts\package_w11.ps1 runs:
;   makensis /DAPP_VERSION=<x.y.z> /DAPP_DIR=<app folder> /DOUT_FILE=<installer.exe> nmr5_rtu.nsi
; Installs the app folder (Qt and VC++ runtime inside) to Program Files, adds a Start menu shortcut
; and an uninstaller listed in "Installed apps". The installer stub is x86 and serves amd64 and arm64.

!ifndef APP_VERSION | APP_DIR | OUT_FILE
  !error "Pass /DAPP_VERSION, /DAPP_DIR and /DOUT_FILE"
!endif

; Display name and slug: the same values as CMakeLists.txt (tests\check_version.cmake compares them).
!define APP_NAME "NMR5 RTU BitByte (C++)"
!define APP_SLUG "nmr5-rtu-bitbyte-cpp"
!define APP_EXE "bin\${APP_SLUG}.exe"
!define UNINSTALL_ROOT "Software\Microsoft\Windows\CurrentVersion\Uninstall"
!define UNINSTALL_KEY "${UNINSTALL_ROOT}\${APP_SLUG}"
; Uninstall key of the versions up to 0.2.5, installed as "NMR5 RTU".
!define OLD_UNINSTALL_KEY "${UNINSTALL_ROOT}\NMR5RTU"

Unicode true
Name "${APP_NAME} ${APP_VERSION}"
OutFile "${OUT_FILE}"
; Version resource of the installer exe (Properties > Details).
VIProductVersion "${APP_VERSION}.0"
VIFileVersion "${APP_VERSION}.0"
VIAddVersionKey "ProductName" "${APP_NAME}"
VIAddVersionKey "ProductVersion" "${APP_VERSION}"
VIAddVersionKey "FileVersion" "${APP_VERSION}"
VIAddVersionKey "FileDescription" "${APP_NAME} installer"
VIAddVersionKey "CompanyName" "Mauricio Menon"
VIAddVersionKey "LegalCopyright" "Mauricio Menon"
Icon "${__FILEDIR__}\..\sfx\nmr5_rtu.ico"
UninstallIcon "${__FILEDIR__}\..\sfx\nmr5_rtu.ico"
; No directory page: the uninstaller removes fixed subfolders of this one folder only.
InstallDir "$PROGRAMFILES64\${APP_NAME}"
RequestExecutionLevel admin
SetCompressor /SOLID lzma

Page instfiles
UninstPage uninstConfirm
UninstPage instfiles

Section "Install"
  SetShellVarContext all
  SetRegView 64

  ; Upgrade from the old name: run the old uninstaller silently and remove its folder, so there are
  ; never two copies. "_?=" makes it run in place and wait; it cannot delete itself that way.
  ReadRegStr $R0 HKLM "${OLD_UNINSTALL_KEY}" "UninstallString"
  ReadRegStr $R1 HKLM "${OLD_UNINSTALL_KEY}" "InstallLocation"
  StrCmp $R0 "" old_done
  StrCmp $R1 "" old_done
  IfFileExists "$R1\uninstall.exe" 0 old_key
  ExecWait '$R0 /S _?=$R1'
  Delete "$R1\uninstall.exe"
  RMDir /r "$R1"
  old_key:
  DeleteRegKey HKLM "${OLD_UNINSTALL_KEY}"
  old_done:

  ; An older version may have files this one no longer ships.
  RMDir /r "$INSTDIR\bin"
  RMDir /r "$INSTDIR\share"
  SetOutPath "$INSTDIR"
  File /r "${APP_DIR}\*.*"
  WriteUninstaller "$INSTDIR\uninstall.exe"
  CreateShortCut "$SMPROGRAMS\${APP_NAME}.lnk" "$INSTDIR\${APP_EXE}"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "${APP_NAME}"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${APP_VERSION}"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "Publisher" "Mauricio Menon"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\${APP_EXE}"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoRepair" 1
SectionEnd

Section "Uninstall"
  SetShellVarContext all
  SetRegView 64
  Delete "$SMPROGRAMS\${APP_NAME}.lnk"
  RMDir /r "$INSTDIR\bin"
  RMDir /r "$INSTDIR\share"
  Delete "$INSTDIR\uninstall.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKLM "${UNINSTALL_KEY}"
SectionEnd
