<div align="center">
<img width="1200" height="475" alt="GHBanner" src="https://github.com/user-attachments/assets/0aa67016-6eaf-458a-adb2-6e31a0763ed6" />
</div>

# Run and deploy your AI Studio app

This contains everything you need to run your app locally.

View your app in AI Studio: https://ai.studio/apps/03717392-a10d-44f4-80f2-0d50ced36495

## Run Locally

**Prerequisites:**  Node.js


1. Install dependencies:
   `npm install`
2. Set the `GEMINI_API_KEY` in [.env.local](.env.local) to your Gemini API key
3. Run the app:
   `npm run dev`

## Android

Use Node.js 22 or later, JDK 21, and the Android SDK Platform 36 and Build-Tools 35.0.0 packages. Configure the Android SDK before running Gradle. Capacitor generates the native plugin files during sync.

```sh
npm ci
npm run cap:sync
cd android
./gradlew :app:assembleDebug
```

The app ID remains `com.neoapps.aicrawl`. Signed releases use the existing release keystore and Gradle signing variables `KEYSTORE_PATH`, `KEYSTORE_PASSWORD`, `KEY_ALIAS`, and `KEY_PASSWORD`. Keep keystores and passwords outside the repository.
