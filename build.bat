@echo off

:: ---- Setup MSVC Environment ------------------------------------------------
where cl.exe >nul 2>nul
if %ERRORLEVEL% equ 0 goto env_ok

call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64

where cl.exe >nul 2>nul
if %ERRORLEVEL% equ 0 goto env_ok

echo [ERROR] Could not set up the MSVC build environment.
echo         Please ensure Visual Studio 2022 Community is installed.
pause
exit /b 1

:env_ok

setlocal EnableDelayedExpansion

:: =============================================================================
:: build.bat  --  Build script for the Mini C-like Compiler (MSVC / cl.exe)
::
:: Usage:
::   build.bat                -- Release build only
::   build.bat debug          -- Debug build
::   build.bat clean          -- Remove all build artefacts
::   build.bat run            -- Build + run all 8 valid test files
::   build.bat run_invalid    -- Build + run all 10 invalid single-error tests
::   build.bat run_recovery   -- Build + run test_recovery.c
::   build.bat run_all        -- Build + run all three test suites in sequence
:: =============================================================================

set COMPILER=cl.exe
set OUT=build\minicompiler.exe
set SRC=src\main.cpp src\error_handler.cpp src\symbol_table.cpp src\lexer.cpp src\parser.cpp src\semantic.cpp src\codegen.cpp
set INC=/Isrc
set FLAGS=/std:c++17 /W4 /EHsc

:: ---- Handle special targets before compiling --------------------------------
if "%~1"=="clean" goto do_clean

:: ---- Set build mode flags ---------------------------------------------------
if "%~1"=="debug" (
    set FLAGS=!FLAGS! /Zi /Od /DDEBUG
    echo [Build] Mode: DEBUG
) else (
    set FLAGS=!FLAGS! /O2
    echo [Build] Mode: RELEASE
)

:: ---- Create build directory -------------------------------------------------
if not exist build mkdir build

:: ---- Compile ----------------------------------------------------------------
echo [Build] Compiling...
echo   Compiler : !COMPILER!
echo   Output   : %OUT%
echo.

!COMPILER! !FLAGS! !INC! %SRC% /Fe%OUT% /nologo

if errorlevel 1 (
    echo.
    echo [FAILED] Build failed with errors.
    exit /b 1
)

echo.
echo [OK] Build succeeded: %OUT%

:: ---- Dispatch run targets ---------------------------------------------------
if "%~1"=="run"          goto do_run
if "%~1"=="run_invalid"  goto do_run_invalid
if "%~1"=="run_recovery" goto do_run_recovery
if "%~1"=="run_all"      goto do_run_all
goto end

:: -----------------------------------------------------------------------------
:do_run
call :do_run_valid_internal
goto end

:do_run_valid_internal
echo.
echo ############################################################
echo  [RUN ALL VALID TESTS] Running each valid test program
echo ############################################################

echo.
echo ============================================================
echo  [1/8] ARITHMETIC  ^>  tests\test_val_arithmetic.c
echo ============================================================
%OUT% tests\test_val_arithmetic.c --all
echo.

echo ============================================================
echo  [2/8] CONDITIONALS  ^>  tests\test_val_conditionals.c
echo ============================================================
%OUT% tests\test_val_conditionals.c --all
echo.

echo ============================================================
echo  [3/8] LOOPS  ^>  tests\test_val_loops.c
echo ============================================================
%OUT% tests\test_val_loops.c --all
echo.

echo ============================================================
echo  [4/8] FUNCTIONS  ^>  tests\test_val_functions.c
echo ============================================================
%OUT% tests\test_val_functions.c --all
echo.

echo ============================================================
echo  [5/8] RECURSION  ^>  tests\test_val_recursion.c
echo ============================================================
%OUT% tests\test_val_recursion.c --all
echo.

echo ============================================================
echo  [6/8] SCOPES  ^>  tests\test_val_scopes.c
echo ============================================================
%OUT% tests\test_val_scopes.c --all
echo.

echo ============================================================
echo  [7/8] INPUT/OUTPUT  ^>  tests\test_val_io.c
echo ============================================================
%OUT% tests\test_val_io.c --all
echo.

echo ============================================================
echo  [8/8] LOGICAL OPS  ^>  tests\test_val_logical.c
echo ============================================================
%OUT% tests\test_val_logical.c --all
echo.

echo ############################################################
echo  [RUN ALL VALID TESTS] Done.
echo ############################################################
goto :eof

:do_run_invalid
call :do_run_invalid_internal
goto end

:do_run_invalid_internal
echo.
echo ############################################################
echo  [RUN ALL INVALID TESTS] Running each single-error test program
echo ############################################################

echo.
echo ============================================================
echo  [1/10] UNDECLARED VARIABLE  ^>  tests\test_err_undeclared.c
echo ============================================================
%OUT% tests\test_err_undeclared.c --all
echo.

echo ============================================================
echo  [2/10] TYPE MISMATCH  ^>  tests\test_err_type_mismatch.c
echo ============================================================
%OUT% tests\test_err_type_mismatch.c --all
echo.

echo ============================================================
echo  [3/10] VARIABLE REDECLARATION  ^>  tests\test_err_redeclaration.c
echo ============================================================
%OUT% tests\test_err_redeclaration.c --all
echo.

echo ============================================================
echo  [4/10] WRONG ARGUMENT COUNT  ^>  tests\test_err_arg_count.c
echo ============================================================
%OUT% tests\test_err_arg_count.c --all
echo.

echo ============================================================
echo  [5/10] RETURN TYPE MISMATCH  ^>  tests\test_err_return_mismatch.c
echo ============================================================
%OUT% tests\test_err_return_mismatch.c --all
echo.

echo ============================================================
echo  [6/10] CALL NON-FUNCTION  ^>  tests\test_err_call_non_func.c
echo ============================================================
%OUT% tests\test_err_call_non_func.c --all
echo.

echo ============================================================
echo  [7/10] BREAK/CONTINUE OUTSIDE LOOP  ^>  tests\test_err_loop_control.c
echo ============================================================
%OUT% tests\test_err_loop_control.c --all
echo.

echo ============================================================
echo  [8/10] RETURN FROM VOID FUNCTION  ^>  tests\test_err_void_return.c
echo ============================================================
%OUT% tests\test_err_void_return.c --all
echo.

echo ============================================================
echo  [9/10] UNINITIALIZED VARIABLE WARNING  ^>  tests\test_err_uninitialized.c
echo ============================================================
%OUT% tests\test_err_uninitialized.c --all
echo.

echo ============================================================
echo  [10/10] FLOAT MODULO OPERAND  ^>  tests\test_err_float_modulo.c
echo ============================================================
%OUT% tests\test_err_float_modulo.c --all
echo.

echo ############################################################
echo  [RUN ALL INVALID TESTS] Done.
echo ############################################################
goto :eof

:: -----------------------------------------------------------------------------
:do_run_recovery
echo.
echo ============================================================
echo  [TEST] RECOVERY SOURCE  ^>  tests\test_recovery.c
echo ============================================================
%OUT% tests\test_recovery.c --all
echo.
goto end

:: -----------------------------------------------------------------------------
:do_run_all
echo.
echo ############################################################
echo  [RUN ALL] Running all test cases
echo ############################################################

echo.
echo ============================================================
echo  [1/3] INDIVIDUAL VALID TESTS
echo ============================================================
call :do_run_valid_internal
echo.

echo ============================================================
echo  [2/3] INDIVIDUAL INVALID TESTS
echo ============================================================
call :do_run_invalid_internal
echo.

echo ============================================================
echo  [3/3] RECOVERY SOURCE  ^>  tests\test_recovery.c
echo ============================================================
%OUT% tests\test_recovery.c --all
echo.

echo ############################################################
echo  [RUN ALL] Done.
echo ############################################################
goto end

:: -----------------------------------------------------------------------------
:do_clean
echo [Clean] Removing build directory...
if exist build rmdir /s /q build
echo [OK] Clean complete.
exit /b 0

:end
endlocal
