
rem ── madbomb.proto (Mad Bomb 게임 서버용) ──────────────────────────────
protoc.exe -I=./ --cpp_out=. madbomb.proto
IF ERRORLEVEL 1 (
    echo [ERROR] madbomb.proto 빌드 실패
    PAUSE
    EXIT /B 1
)

XCOPY /Y madbomb.pb.h  "..\MadBomb\"
XCOPY /Y madbomb.pb.cc "..\MadBomb\"
echo [OK] madbomb.pb.h / madbomb.pb.cc → MadBomb 복사 완료

