# Spectra for Mac

Extract this folder. Open Terminal in the extracted folder. Install Apple's command line tools with `xcode-select --install` if missing. Install Homebrew from https://brew.sh if needed.

    brew install qtbase cmake
    bash build.sh

The script builds build/Spectra.app, runs the parser checks and launches the viewer. Keep Homebrew Qt installed. The app is linked to local Qt libraries and is not packaged for distribution. After editing the source, run the script again.

## First run

Drag demo.csv and comparison.txt into the window together. Each synthetic trace has 1,401 rows. The largest peaks should appear near 1003 and 1013. Select a filename to change its columns. Toggle the checkboxes to hide traces. Drag horizontally to zoom, then double-click to reset. Normalization scales each trace independently for display only. PNG saves the plot without the file list.

## File assumptions

Use plain UTF-8 or ASCII numeric tables with one sample per row. The parser selects the most frequent usable row width and delimiter. Use Skip lines before opening a file with numeric metadata. Non-numeric headers are ignored. Verify row count and units, particularly for files with multiple tables. A lone column uses a zero-based index. Decimal commas in single-column files are ambiguous. Convert them to decimal points first. Missing values can cause skipped rows, with lines drawn between remaining points. Complex quoted CSV, binary formats and automatic unit conversion are unsupported.

## Code

- spectrum.hpp contains the standalone C++17 parser.
- test.cpp exercises the parser independently of Qt.
- main.cpp contains Viewer for file handling and controls and Plot for QPainter rendering and zoom.
- CMakeLists.txt defines the application and parser test targets.
