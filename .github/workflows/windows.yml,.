name: VST3 Windows
on: [push, workflow_dispatch]
jobs:
  build:
    runs-on: windows-latest
    steps:
      - uses: actions/checkout@v4
      - run: cmake -B build -A x64
      - run: cmake --build build --config Release --parallel
      - run: ./build/Release/dsptest.exe
      - uses: actions/upload-artifact@v4
        with:
          name: PRESET-ADRIANMUISC-VST3
          path: build/PA_artefacts/Release/VST3/
