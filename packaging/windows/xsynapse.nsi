; Edition:
;;  24/12/2026 by Tsukini
;
; File Name:
;;  xsynapse.nsi
;
; File Description:
;;  Windows installer of xsynapse (NSIS): the files of the portable zip, Start menu, the folder added to the PATH of the
;;  machine, Add or remove programs, uninstaller.
;;  Built by make_setup.sh, which gives VERSION, SOURCE (the unzipped folder), FILES (what the uninstaller removes)
;;  and OUTFILE

Unicode true
SetCompressor /SOLID lzma

!ifndef VERSION | SOURCE | FILES | OUTFILE
    !error "run packaging/windows/make_setup.sh"
!endif
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\xsynapse"
; The PATH stays a REG_EXPAND_SZ and is never read by NSIS (its strings are cut at 1024 characters)
!define ENVIRONMENT "HKLM:\SYSTEM\CurrentControlSet\Control\Session Manager\Environment"
!define READ_PATH "$$p = @((Get-Item '${ENVIRONMENT}').GetValue('Path', '', 'DoNotExpandEnvironmentNames') -split ';' -ne '' -ne '$INSTDIR')"
!define WRITE_PATH "Set-ItemProperty -Path '${ENVIRONMENT}' -Name Path -Type ExpandString -Value"

!include "MUI2.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"

Name "xsynapse ${VERSION}"
OutFile "${OUTFILE}"
InstallDir "$PROGRAMFILES64\xsynapse"
RequestExecutionLevel admin
BrandingText "xsynapse ${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "xsynapse"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "FileDescription" "xsynapse installer"
VIAddVersionKey "CompanyName" "TsukiNi22"
VIAddVersionKey "LegalCopyright" "MIT"

!define MUI_ICON "${__FILEDIR__}/xsynapse.ico"
!define MUI_UNICON "${__FILEDIR__}/xsynapse.ico"
!define MUI_ABORTWARNING

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "${SOURCE}/LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "French"

Function .onInit
    ${IfNot} ${RunningX64}
        MessageBox MB_ICONSTOP "xsynapse needs a 64 bits Windows." /SD IDOK
        Abort
    ${EndIf}
    SetRegView 64
    SetShellVarContext all

    ; An update goes where the program is (InstallDirRegKey would read the 32 bits view); /D= still wins
    ${If} $INSTDIR == "$PROGRAMFILES64\xsynapse"
        ReadRegStr $0 HKLM "Software\xsynapse" "InstallDir"
        ${If} $0 != ""
            StrCpy $INSTDIR $0
        ${EndIf}
    ${EndIf}
FunctionEnd

Function un.onInit
    SetRegView 64
    SetShellVarContext all
FunctionEnd

Section "xsynapse"
    ; A folder of its own or an update: never mixed with files of something else
    ${DirState} "$INSTDIR" $0
    ${If} $0 == 1
    ${AndIfNot} ${FileExists} "$INSTDIR\xsynapse.exe"
        MessageBox MB_ICONSTOP "$INSTDIR is not empty: choose a folder of its own for xsynapse." /SD IDOK
        SetErrorLevel 2
        Abort
    ${EndIf}

    SetOutPath "$INSTDIR"
    File /r "${SOURCE}/*"
    File "/oname=xsynapse.ico" "${__FILEDIR__}/xsynapse.ico"
    WriteUninstaller "$INSTDIR\uninstall.exe"

    ; Start menu
    CreateDirectory "$SMPROGRAMS\xsynapse"
    CreateShortcut "$SMPROGRAMS\xsynapse\xsynapse.lnk" "$INSTDIR\xsynapse.exe" "gui" "$INSTDIR\xsynapse.ico"
    CreateShortcut "$SMPROGRAMS\xsynapse\Uninstall xsynapse.lnk" "$INSTDIR\uninstall.exe"

    ; Add or remove programs
    WriteRegStr HKLM "Software\xsynapse" "InstallDir" "$INSTDIR"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "xsynapse"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${VERSION}"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "Publisher" "TsukiNi22"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "URLInfoAbout" "https://github.com/TsukiNi22/xsynapse"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\xsynapse.ico"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoModify" 1
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoRepair" 1

    ; "xsynapse" from any new terminal
    nsExec::ExecToLog `powershell -NoProfile -Command "${READ_PATH}; ${WRITE_PATH} (($$p + '$INSTDIR') -join ';')"`
    Pop $0
    SendMessage ${HWND_BROADCAST} ${WM_WININICHANGE} 0 "STR:Environment" /TIMEOUT=5000
SectionEnd

Section "Uninstall"
    nsExec::ExecToLog `powershell -NoProfile -Command "${READ_PATH}; ${WRITE_PATH} ($$p -join ';')"`
    Pop $0
    SendMessage ${HWND_BROADCAST} ${WM_WININICHANGE} 0 "STR:Environment" /TIMEOUT=5000
    ; Only what the setup wrote, one by one: the folder chosen may hold other files.
    ; The vaults, the settings and the history of the user are never touched
    !include "${FILES}"
    Delete "$INSTDIR\xsynapse.ico"
    Delete "$INSTDIR\uninstall.exe"
    RMDir "$INSTDIR"
    Delete "$SMPROGRAMS\xsynapse\xsynapse.lnk"
    Delete "$SMPROGRAMS\xsynapse\Uninstall xsynapse.lnk"
    RMDir "$SMPROGRAMS\xsynapse"
    DeleteRegKey HKLM "${UNINSTALL_KEY}"
    DeleteRegKey HKLM "Software\xsynapse"
SectionEnd
