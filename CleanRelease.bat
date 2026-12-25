title ToDoList_Dev Release Clean

ECHO OFF
CLS

ECHO ToDoList_Dev Release Clean
ECHO ==========================
ECHO:

PUSHD "%~dp0"
SET REPO=%CD%
ECHO REPO = %REPO%
ECHO:

IF NOT EXIST %REPO%\Core EXIT
IF NOT EXIST %REPO%\Plugins EXIT

REM - Use MSBuild for both core and plugins
CALL %REPO%\FindTools.bat

ECHO MSBUILD  = %MSBUILD%
ECHO ARCH     = %TDL_HOST_ARCH% %MSBUILD_ARCH_ARGS%
ECHO:

IF NOT DEFINED MSBUILD (
ECHO [41m Unable to locate MSBuild.exe!![0m
ECHO:
PAUSE
EXIT
)

ECHO Cleaning ToDoList Core 
ECHO ======================
ECHO:

SET SOLUTION=%REPO%\Core\ToDoList_Core.sln

ECHO SOLUTION = %SOLUTION%
ECHO:

%MSBUILD% %SOLUTION% /t:Clean /p:Configuration="Unicode Release" /m /v:normal %MSBUILD_ARCH_ARGS%
ECHO:

ECHO Cleaning ToDoList Plugins
ECHO =========================
ECHO:

SET SOLUTION=%REPO%\Plugins\ToDoList_Plugins.sln

ECHO SOLUTION = %SOLUTION%
ECHO:

%MSBUILD% %SOLUTION% /t:Clean /p:Configuration=Release /m /v:normal %MSBUILD_ARCH_ARGS%

PAUSE
POPD
