@echo off

set backing=c:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe
set virtualized=c:\windows\system32\winver.exe

bindutil.exe --link %virtualized% %backing% --dump
echo created link from %virtualized% to %backing%
pause

start c:\windows\system32\winver.exe
pause

bindutil.exe --unlink %virtualized% --dump
