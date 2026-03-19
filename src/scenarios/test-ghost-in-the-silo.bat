@echo off
set backing=c:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe
set virtualized=c:\windows\system32\winver.exe

pause
.\bindutil.exe --interface raw --link %virtualized% %backing% \bindghosting-job --link %backing% %virtualized% --dump --dump \bindghosting-job --runj \bindghosting-job c:\windows\system32\cmd.exe

.\bindutil.exe --interface raw --unlink %backing% --dump --dump \bindghosting-job

