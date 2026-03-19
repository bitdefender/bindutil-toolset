@echo off

set testdir=c:\bindflt-test-dir
mkdir %testdir%

set backing=%testdir%\backing.txt
set virtualized=%testdir%\virtualized.txt

echo "backing" > %backing%

echo file %backing% contents
more %backing%
echo file %virtualized% contents
more %virtualized%

pause

bindutil.exe --link %virtualized% %backing% --dump
more %backing%
more %virtualized%

pause

bindutil.exe --unlink %virtualized% --dump
echo file %backing% contents
more %backing%
echo file %virtualized% contents
more %virtualized%

pause

rmdir %testdir% /S /Q