@echo off
set backing=c:\Windows\System32\curl.exe
set virtualized=C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe

echo %backing%
echo %virtualized%

curl ro.wikipedia.org -v
pause

.\bindutil.exe --fwallow "%virtualized%" "ro.wikipedia.org"
echo "ro.wikipedia.org block rule added"
pause

curl ro.wikipedia.org -v
echo ERRORLEVEL=%ERRORLEVEL%
pause

.\bindutil.exe --interface raw --link "%virtualized%" %backing% \bindghosting-job --runj \bindghosting-job c:\windows\system32\cmd.exe /c "\"%virtualized%"\" ro.wikipedia.org -v
.\bindutil.exe --fwclean