# AI Crawl — Android and Play Store release

AI Crawl's **browser/Capacitor** Android client and the **Unreal Engine native
KINNULL game** are different release artifacts. An APK produced here is not the
Unreal game and must not be advertised as the native StrataCast exclusive.

## Supported migration baseline

- Capacitor 8.6.x core, Android, and CLI; all installed Capacitor plugins on v8.
- Node.js 22 or newer; automated Android build uses Node.js 24.
- Android Studio 2025.2.1 or newer, JDK 21, and Android SDK Platform 36.
- Android Gradle Plugin 8.13.0 and Gradle wrapper 8.14.3.
- Android app ID: `com.neoapps.aicrawl`; `minSdk 24`, `targetSdk 36`.
- The checked-in Gradle and plugin files require `npx cap sync android` to
  generate the native plugin integration. Generated files are not checked in.

The planned Capacitor 9 migration must be assessed separately; this v8
upgrade does **not** constitute a completed v9 migration.

## Reproducible browser build and Android debug install

```bash
npm ci
node scripts/check-dependency-integrity.mjs
npm run lint
npm run test:unit
npm run build
npx cap sync android
cd android
./gradlew --no-daemon :app:assembleDebug
```

The debug APK is `android/app/build/outputs/apk/debug/app-debug.apk`. The
`AI Crawl Capacitor Android Debug Build` GitHub workflow runs these checks
on Linux and uploads the APK only when the native build succeeds. The workflow
cannot demonstrate Android readiness if GitHub Actions runners cannot start.

Android runtime testing still requires installation and gameplay on a real
device. A successful web build is not an Android certification.

## Signed release

Keep release keys outside the repository and outside public logs. Set the
existing native signing variables in a private runner/environment:

```text
KEYSTORE_PATH
KEYSTORE_PASSWORD
KEY_ALIAS
KEY_PASSWORD
```

Use the existing `android:build` (APK) or `android:bundle` (AAB) scripts
only in an environment with the appropriate signing configuration. Validate
that `versionCode` is monotonically increased before each Play release,
check app signing certificate continuity, and run an internal-testing track
before production rollout.

Do not publish the temporary Android system icon as a finished product icon:
supply a project-owned, license-cleared adaptive launcher icon before release.

## Play Store and commerce

- Play Console: use the `com.neoapps.aicrawl` package name, verified publisher
  account, privacy policy, disclosures, age rating, security and target-SDK
  requirements applicable at release.
- The web-side Stripe checkout/verification code does not by itself establish
  compliant Google Play billing for digital goods. Implement the appropriate
  Play Billing integration and server-side purchase verification for any
  Play-distributed digital items, subject to applicable platform rules and
  regional programs.
- Product rewards must be authorized against server-side transactions and
  entitlement records. Client-side return parameters alone do not grant
  purchased items.
- Never use testnet economy receipts, mock saves or browser preview passes as
  evidence of live payments, shipped Unreal builds, or real multiplayer.

## Release gates

1. `npm ci` succeeds without bypassing peer dependency validation.
2. TypeScript, game/unit tests, contract tests and bundle build pass.
3. Capacitor native sync and Gradle debug build succeed.
4. Device installation, input, save/restore, and upgrade paths are exercised.
5. Release signing, asset inventory, permission review and store disclosures
   are confirmed.
6. Commercial and Unreal-native release evidence is tracked separately.

Until the GitHub billing lock is resolved and these gates are measured, the
Capacitor 8 migration is **source-updated, not release-certified**.
