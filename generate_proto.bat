@echo off
rem Mad Bomb proto 생성 단축 스크립트
rem 실제 작업은 Protobuf\GenPackets.bat 에서 수행

cd /d "%~dp0Protobuf"
call GenPackets.bat
