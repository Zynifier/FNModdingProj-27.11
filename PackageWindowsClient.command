#!/bin/bash
# Packages FortniteGame for Windows (Win64) using the Windows engine, run inside the Parallels VM.
# Note: this engine distribution has no Client target type, so the Game target is packaged (it is the playable client).
# Output goes to the default stage location: <project>/Saved/StagedBuilds/Windows (no archive step).

# ---- settings -------------------------------------------------------------------------------
VM_NAME="Windows 11"
WIN_ENGINE='C:\UE\Engine'                          # Windows installed-build engine, stored on the VM disk (not the Mac share)
CLIENT_CONFIG="Shipping"                             # The compact C:\UE engine only has Shipping for game targets
# ---------------------------------------------------------------------------------------------

set -u
PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"
UPROJECT_NAME="$(basename "$(ls "$PROJECT_DIR"/*.uproject | head -1)")"

case "$PROJECT_DIR" in "$HOME"/*) ;; *) echo "Project must live inside $HOME so the VM can see it as Z:\\"; exit 1;; esac

# Mac path -> Windows path on the Z: drive (Parallels "Mac Home"). The project uses Z: so Unreal never sees a UNC path.
to_win() { local rel="${1#$HOME/}"; echo "Z:\\${rel//\//\\}"; }
WIN_PROJECT="$(to_win "$PROJECT_DIR")\\$UPROJECT_NAME"

command -v prlctl >/dev/null || { echo "prlctl not found. Is Parallels Desktop installed?"; exit 1; }

STATE="$(prlctl list -a 2>/dev/null | grep -F "$VM_NAME" | awk '{print $2}')"
if [ "$STATE" != "running" ]; then
  echo "Starting VM '$VM_NAME'..."
  prlctl start "$VM_NAME" >/dev/null || exit 1
  until prlctl exec "$VM_NAME" cmd /c "exit 0" >/dev/null 2>&1; do sleep 3; done
fi

mkdir -p "$PROJECT_DIR/Saved/Logs"
LOG="$PROJECT_DIR/Saved/Logs/PackageWindowsClient.log"
WIN_CMD_MAC="$PROJECT_DIR/Saved/PackageWindowsClient.cmd"
WIN_CMD="$(to_win "$WIN_CMD_MAC")"

# Windows-side script. Use the engine's native win-arm64 dotnet, so UBT picks the ARM64-hosted MSVC
# cross-compiler (Hostarm64\x64): much faster than running everything under x64 emulation, same x64 output.
cat > "$WIN_CMD_MAC" <<EOF
@echo off
rem Parallels can reshuffle drive letters after a crash; make sure Z: is the Mac home folder.
net use | findstr /i /c:"Z:" | findstr /i /c:"\\\\Mac\\Home" >nul || ( net use Z: /delete /y >nul 2>&1 & net use Z: \\\\Mac\\Home /persistent:no >nul 2>&1 )
set UE_DOTNET_VERSION=6.0.302
set UE_DOTNET_DIR=$WIN_ENGINE\\Binaries\\ThirdParty\\DotNet\\6.0.302\\win-arm64
set PATH=%UE_DOTNET_DIR%;%PATH%
set DOTNET_ROOT=%UE_DOTNET_DIR%
set DOTNET_MULTILEVEL_LOOKUP=0
set DOTNET_ROLL_FORWARD=LatestMajor
call "$WIN_ENGINE\\Build\\BatchFiles\\RunUAT.bat" BuildCookRun ^
  -project="$WIN_PROJECT" ^
  -noP4 -utf8output -unattended ^
  -platform=Win64 -clientconfig=$CLIENT_CONFIG ^
  -build -cook -stage -pak ^
  -ubtargs="-MaxParallelActions=5"
exit /b %ERRORLEVEL%
EOF

echo "Packaging $UPROJECT_NAME  (Windows client / $CLIENT_CONFIG)"
echo "Log: $LOG"
echo "Output: $PROJECT_DIR/Saved/StagedBuilds/Windows"
echo

# Make sure Z: is the Mac home folder before launching anything from it (Parallels can reshuffle letters after a crash).
prlctl exec "$VM_NAME" --current-user cmd /c 'net use | findstr /i /c:"Z:" | findstr /i /c:"\\Mac\Home" >nul || ( net use Z: /delete /y >nul 2>&1 & net use Z: \\Mac\Home /persistent:no >nul 2>&1 )' >/dev/null 2>&1

# --current-user runs in your logged-in Windows session, where Z: is already mapped by Parallels.
# The Parallels shared folder (Z:) sometimes drops reads under heavy load, which kills the shader
# compiler mid-cook ("cannot find ShaderCompileWorker.exe", "directory does not exist"). Shader results
# are cached, so simply retrying gets further each time.
MAX_ATTEMPTS=8
: > "$LOG"
for ((ATTEMPT=1; ATTEMPT<=MAX_ATTEMPTS; ATTEMPT++)); do
  echo "=== Attempt $ATTEMPT of $MAX_ATTEMPTS ===" | tee -a "$LOG"
  prlctl exec "$VM_NAME" --current-user cmd /c "$WIN_CMD" 2>&1 | tee -a "$LOG"
  RC=${PIPESTATUS[0]}
  [ "$RC" -eq 0 ] && break
  [ "$ATTEMPT" -lt "$MAX_ATTEMPTS" ] && { echo "Attempt $ATTEMPT failed (exit $RC), retrying in 10s..." | tee -a "$LOG"; sleep 10; }
done

echo
if [ "$RC" -eq 0 ]; then
  echo "Done. Staged build: $PROJECT_DIR/Saved/StagedBuilds/Windows"
  open "$PROJECT_DIR/Saved/StagedBuilds" 2>/dev/null
else
  echo "Packaging FAILED (exit code $RC). See $LOG"
fi
read -n 1 -s -r -p "Press any key to close..."
exit "$RC"
