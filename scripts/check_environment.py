#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
check_environment.py
====================
Pre-check / onboarding environment diagnostics for direct_connect.
Zero credentials or MT5 logins required.

Checks:
  1. Host OS, architecture, Python version (>= 3.10 recommended)
  2. Rust toolchain (`rustc`, `cargo`)
  3. Native C/C++ build toolchain (`cl` on Windows, `cc`/`clang`/`gcc` on Unix)
  4. Optional `.NET SDK` (`dotnet`) for C# FFI bindings
  5. Optional TCP:443 reachability (`--probe-host <HOST> --probe-port 443`)

Usage:
  python scripts/check_environment.py
  python scripts/check_environment.py --probe-host access.metatrader5.com --probe-port 443
  python scripts/check_environment.py --json
  python scripts/check_environment.py --self-test
"""

from __future__ import annotations

import argparse
import json
import os
import platform
import shutil
import socket
import subprocess
import sys
import time
from typing import Any, Dict, List, Optional, Tuple


def _run_version(cmd: List[str]) -> Tuple[bool, str]:
    exe = shutil.which(cmd[0])
    if not exe:
        return False, "not found"
    try:
        proc = subprocess.run(cmd, capture_output=True, text=True, timeout=5, check=False)
        out = (proc.stdout or proc.stderr or "").strip().splitlines()
        return proc.returncode == 0, (out[0].strip() if out else f"exit={proc.returncode}")
    except Exception as exc:
        return False, str(exc)


def _check_c_toolchain(system_name: str) -> Dict[str, Any]:
    candidates = ["cl", "clang", "gcc", "cc"] if system_name == "Windows" else ["cc", "clang", "gcc"]
    found: List[str] = []
    for tool in candidates:
        path = shutil.which(tool)
        if path:
            found.append(f"{tool} ({path})")
    return {
        "ok": bool(found) or system_name == "Windows",
        "detected": found,
        "note": (
            "MSVC Build Tools (vswhere/cl) recommended on Windows if not running inside Developer Prompt"
            if system_name == "Windows" and not found
            else "C compiler detected" if found else "Install build-essential / Xcode CLT"
        ),
    }


def _probe_tcp(host: str, port: int, timeout_sec: float = 4.0) -> Dict[str, Any]:
    t0 = time.monotonic()
    try:
        with socket.create_connection((host, port), timeout=timeout_sec):
            elapsed_ms = round((time.monotonic() - t0) * 1000.0, 2)
            return {"host": host, "port": port, "reachable": True, "elapsed_ms": elapsed_ms}
    except Exception as exc:
        elapsed_ms = round((time.monotonic() - t0) * 1000.0, 2)
        return {
            "host": host,
            "port": port,
            "reachable": False,
            "elapsed_ms": elapsed_ms,
            "error": str(exc),
        }


def collect_diagnostics(probe_host: Optional[str] = None, probe_port: int = 443) -> Dict[str, Any]:
    sys_name = platform.system()
    py_ver = f"{sys.version_info.major}.{sys.version_info.minor}.{sys.version_info.micro}"
    py_ok = (sys.version_info.major, sys.version_info.minor) >= (3, 10)

    rustc_ok, rustc_ver = _run_version(["rustc", "--version"])
    cargo_ok, cargo_ver = _run_version(["cargo", "--version"])
    dotnet_ok, dotnet_ver = _run_version(["dotnet", "--version"])
    c_info = _check_c_toolchain(sys_name)

    tcp_probe = _probe_tcp(probe_host, probe_port) if probe_host else None

    blockers: List[str] = []
    warnings: List[str] = []
    if not py_ok:
        warnings.append(f"Python 3.10+ recommended (found {py_ver})")
    if not rustc_ok or not cargo_ok:
        blockers.append("Rust toolchain (rustc / cargo via rustup) is required to build runtime_rust")
    if not c_info["detected"]:
        warnings.append(c_info["note"])
    if not dotnet_ok:
        warnings.append(".NET SDK (optional) not found — required only for C# FFI sample")
    if tcp_probe is not None and not tcp_probe["reachable"]:
        warnings.append(f"TCP {probe_host}:{probe_port} unreachable: {tcp_probe.get('error')}")

    status = "READY" if not blockers else "MISSING_PREREQS"
    return {
        "status": status,
        "os": {
            "system": sys_name,
            "release": platform.release(),
            "machine": platform.machine(),
        },
        "python": {"version": py_ver, "ok": py_ok},
        "rust": {
            "rustc_ok": rustc_ok,
            "rustc_version": rustc_ver,
            "cargo_ok": cargo_ok,
            "cargo_version": cargo_ver,
        },
        "c_toolchain": c_info,
        "dotnet": {"ok": dotnet_ok, "version": dotnet_ver, "optional": True},
        "tcp_probe": tcp_probe,
        "blockers": blockers,
        "warnings": warnings,
    }


def render_japanese_summary(report: Dict[str, Any]) -> str:
    os_info = report["os"]
    rust = report["rust"]
    py = report["python"]
    dn = report["dotnet"]
    lines = [
        "============================================================",
        f"  環境チェック結果: {report['status']}",
        "============================================================",
        f"- OS          : {os_info['system']} {os_info['release']} ({os_info['machine']})",
        f"- Python      : {py['version']} ({'OK' if py['ok'] else '要確認: 3.10+ 推奨'})",
        f"- Rust / Cargo: {'OK' if rust['rustc_ok'] and rust['cargo_ok'] else '未導入'} ({rust['rustc_version']} / {rust['cargo_version']})",
        f"- C ツール鎖  : {', '.join(report['c_toolchain']['detected']) or '未検出 (' + report['c_toolchain']['note'] + ')'}",
        f"- .NET SDK    : {'OK (' + dn['version'] + ')' if dn['ok'] else '未導入 (C# FFI 利用時のみ必要 / 任意)'}",
    ]
    if report["tcp_probe"] is not None:
        tp = report["tcp_probe"]
        lines.append(
            f"- TCP 疎通    : {tp['host']}:{tp['port']} -> "
            + (f"到達可能 ({tp['elapsed_ms']} ms)" if tp["reachable"] else f"到達不可 ({tp.get('error')})")
        )
    if report["blockers"]:
        lines.append("\n[必須対応事項]")
        lines.extend(f"  - {b}" for b in report["blockers"])
    if report["warnings"]:
        lines.append("\n[補足・注意事項]")
        lines.extend(f"  - {w}" for w in report["warnings"])
    return "\n".join(lines)


def run_self_test() -> int:
    rep = collect_diagnostics(probe_host=None)
    assert rep["status"] in ("READY", "MISSING_PREREQS")
    assert "python" in rep and "rust" in rep and "os" in rep
    txt = render_japanese_summary(rep)
    assert "環境チェック結果:" in txt
    print("[PASS] check_environment.py self-test OK")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="Environment pre-check for direct_connect.")
    ap.add_argument("--probe-host", default=None, help="Optional MT5 access host to test TCP reachability (no login)")
    ap.add_argument("--probe-port", type=int, default=443, help="TCP port for --probe-host (default: 443)")
    ap.add_argument("--json", action="store_true", help="Output JSON instead of text summary")
    ap.add_argument("--self-test", action="store_true")
    args = ap.parse_args()

    if args.self_test:
        return run_self_test()

    rep = collect_diagnostics(probe_host=args.probe_host, probe_port=args.probe_port)
    if args.json:
        print(json.dumps(rep, indent=2, ensure_ascii=False))
    else:
        print(render_japanese_summary(rep))
    return 0 if rep["status"] == "READY" else 1


if __name__ == "__main__":
    raise SystemExit(main())
