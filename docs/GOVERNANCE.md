# Pre-Check Package Governance, Scope & Safety Boundaries

## 1. Purpose & Authorized Scope
This pre-check package provides documentation, compatibility summaries, a reference C-ABI header, and an environment checker for evaluating a self-contained, pure-Rust MT5 direct-connect foundation designed exclusively for:
- **Protocol interoperability research & clean-room technical evaluation**
- **Deterministic offline vector verification** (bundled in the full research package for cryptography, compression, frame reassembly, login arithmetic VM, command codecs, OTP verification, and extended order-signing verification)
- **Authorized demo-server connectivity verification** using user-supplied demo credentials

## 2. Clean-Room Declaration
The runtime architecture is implemented in pure Rust (`#![forbid(unsafe_code)]` in protocol, client, calc, and strategy crates, with an isolated C-ABI FFI boundary in `direct-connect-ffi`). It contains:
- **Zero** third-party wrapper DLLs or managed assemblies
- **Zero** official GUI terminal binaries or proprietary broker executables
- **Zero** commercial trading alpha or production credentials
- **Zero** personal identifiable information (PII), real account numbers, real passwords, or real broker access server IPs

## 3. Recipient Responsibility Boundary
- **Intended Audience & Territorial Scope**: This package is designed exclusively for software developers and technical researchers; it is not a consumer (B2C) product and is **not intended for consumers in the EU/EEA**.
- **Workspace Boundary**: Any AI assistant or automation tool operating on this package must strictly restrict file creation, modification, overwriting, and deletion to the package working directory, and must never alter user personal folders, OS system paths, or unrelated projects.
- The recipient is solely responsible for ensuring compliance with broker Terms of Service, applicable financial regulations, and network/security policies in their operating environment.
- No warranty is provided for live execution outcomes; all bundled strategy samples enforce Demo-only guards by default to prevent accidental live orders. While source-code modification or extension for broader research is at the recipient's sole discretion within the personal non-commercial license, extreme caution and thorough demo validation are required.
- **No Vendor Support**: This package is provided as-is for self-directed research with AI assistants; the publisher/seller provides no individual technical support, Q&A, environment setup assistance, or custom maintenance.

## 4. Invariant Code-Level Safety Guardrails
The runtime enforces the following non-bypassable safety controls:
1. **Read-Only Default**: Inspection commands (`--login-only`, `--fetch-bars`) never submit order mutations.
2. **Demo-Only Default Guard**: Bundled order-mutating research strategy samples (`--e2e-demo`, `--run-sample` with live-demo slots) require **both** an explicit `--allow-demo-trade` CLI flag (plus `allow_live_trade = true` in slot config) **and** verified Demo server/account classification (`is_demo_account()` / `ACCOUNT_TRADE_MODE_DEMO` equivalent) as a default safety policy.
3. **Fail-Closed Zero-Retry Policy**: Unknown arithmetic VM opcodes (`ProtoError::UnsolvedVmOpcode`), auth rejections, OTP rejections, and trade execution errors fail closed immediately without automatic blind retries or unverified fallback.
4. **No Embedded Secrets or OTP Seeds**: Passwords and one-time passwords (TOTP) are accepted only at runtime via CLI flags, stdin (`--otp-prompt`), or environment variables (`DIRECT_CONNECT_PASSWORD`, `DIRECT_CONNECT_OTP`), and are redacted in `Debug` output and logs.
5. **Emergency Reduce-Only / Kill Switch**: `--reduce-only` and `--reduce-only-flag <PATH>` (flag-file watcher) block all new entry mutations while allowing exits and cancellations.

## 5. Runtime Parameterization (Client Build, Portal Host, Spec Controls)
- **Client Build Override**: Default client build can be overridden at runtime without recompiling via CLI `--build <U16>`, `ConnectConfig.client_build`, or C# FFI `ConnectOptions.ClientBuild`.
- **Portal Host Override**: Login portal host resolution can be explicitly overridden via CLI `--portal-host <HOST>`, env `DIRECT_CONNECT_PORTAL_HOST`, or `ConnectConfig.portal_host_override`.
