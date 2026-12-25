; What the installer does besides copying files: it replaces the last version, even
; while that runs. CPack writes the installer, and installer.cmake has it use these
; macros.

!include LogicLib.nsh
!include WinMessages.nsh

Var AppWasOpen

; Closes the app that runs from the folder, since Windows lets no one replace the files
; of a running program. It is asked to, as by its close button, and stopped if it is
; still there after ten seconds.
!macro CloseApp folder
    ${For} $R0 1 60
        ClearErrors
        Delete "${folder}\liberoscroller.exe" ; fails while it runs
        ${IfNot} ${Errors}
            ${ExitFor}
        ${EndIf}
        FindWindow $R1 "Main HighGUI class" "LiberoScroller"
        ${If} $R1 <> 0
            StrCpy $AppWasOpen 1
            System::Call "user32::PostMessage(p R1, i ${WM_CLOSE}, p 0, p 0)"
        ${EndIf}
        ${If} $R0 > 50
            nsExec::Exec '"$SYSDIR\taskkill.exe" /F /IM liberoscroller.exe'
            Pop $R1
        ${EndIf}
        Sleep 200
    ${Next}
!macroend

; Removes the installed version with its own uninstaller, so that no file stays that the
; new one has no use for. ExecWait waits only for an uninstaller that runs in place.
!macro RemoveLastVersion
    !insertmacro CloseApp "$INSTDIR"
    ReadRegStr $R2 SHCTX "Software\Isa Maharramov\LiberoScroller" ""
    ${If} $R2 != ""
        !insertmacro CloseApp "$R2"
        ExecWait '"$R2\Uninstall.exe" /S _?=$R2'
    ${EndIf}
!macroend

; Opens the app again if it was closed, as its user may not be able to without it. The
; shell starts it, which keeps it from getting the installer's rights.
!macro ReopenApp
    ${If} $AppWasOpen = 1
        Exec '"$WINDIR\explorer.exe" "$INSTDIR\liberoscroller.exe"'
    ${EndIf}
!macroend
