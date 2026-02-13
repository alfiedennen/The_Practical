@echo off
arduino-cli compile --fqbn esp32:esp32:esp32s3:CDCOnBoot=cdc "D:\Visual Studio Code Projects\FresnelBuild\ThePracticalLean" 2>&1
echo EXIT_CODE=%ERRORLEVEL%
