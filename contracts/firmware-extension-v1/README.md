# Firmware extension API V1

Add your own modules, rules and blocks to the firmware without touching its sources.

1. Create a folder with two files:

   ```json
   // spaghetti-extension.json
   {
     "contract": "spaghettilab.firmware-extension",
     "api_version": 1
   }
   ```

   and a `CMakeLists.txt` that adds your sources to the Zephyr `app` target.
   See `firmware/backbone/tests/firmware_extension_contract/cases/compatible/` for
   a complete, working manifest.

2. Pass the folder to CMake when you build (inside the firmware build container,
   so the path must be visible there):

   ```sh
   west build --sysbuild -b <board> . -- -DSPAGHETTI_FIRMWARE_EXTENSION_DIR=/path/to/my-extension
   ```

The build checks the manifest before loading your CMake code and rejects
incompatible API versions. Without the variable the firmware builds as usual.

Checks:

```sh
python contracts/firmware-extension-v1/verify_contract.py
python firmware/backbone/tools/test_firmware_extension_contract.py
```
