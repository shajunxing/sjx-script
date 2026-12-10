@echo off
pushd %~dp0
set PATH=%CD%\bin;%PATH%
set Include=%CD%\src;%INCLUDE%
set Lib=%CD%\bin;%LIB%
popd
