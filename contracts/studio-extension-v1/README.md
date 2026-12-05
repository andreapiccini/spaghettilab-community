# Flow editor extension API V1

Add screens, background services, command-palette actions and settings panes to
the Flow editor.

1. Create a folder with `spaghetti-studio-extension.json`:

   ```json
   { "contract": "spaghettilab.studio-extension", "api_version": 1 }
   ```

2. Add a JavaScript installer that exports
   `installProductionExtensions(registry)` and registers descriptors with
   `apiVersion: 1`.

3. Point the build to it:

   ```sh
   SPAGHETTI_SOFTWARE_EXTENSION_MANIFEST=/path/to/installer.js npm run dev
   ```

Identifiers must be unique per surface. A missing or incompatible manifest stops
the build before your code is loaded. Without the variable the editor runs with no
extensions.
