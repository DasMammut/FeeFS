# FeeFS technical reference

[FeeFS – Filesystem Architecture and Technical Reference Manual](FeeFS-Technical-Reference.pdf) covers the core and relative APIs, the native storage image format, allocation, paths, buffered I/O and host verification.

The LaTeX entry point is [document.tex](document.tex). The [source evidence map](data/source-evidence.md) links technical claims to the baseline. The [verification record](verification/README.md) includes commands, observations and the measured host ABI.

## Build

From the repository root, put the existing TeX Live binaries on PATH, then run:

    make -C docs pdf

The build uses LuaLaTeX, latexmk and Biber from the same TeX distribution. It needs a recent LaTeX distribution with babel (English), fontspec, microtype, geometry, titlesec, fancyhdr, caption, needspace, booktabs, tabularx, longtable, siunitx, etoolbox, hyperref, cleveref, listings, PGF/TikZ and biblatex. Use a writable TeX cache in restricted environments. For example, set TEXMFCACHE and TEXMFVAR to a dedicated writable temporary directory and set XDG_CACHE_HOME if required by the local Biber setup.

The bundled personal framework and fonts are sufficient for an offline build with the installed dependencies. The PDF is copied from build/document.pdf into this directory. Run make -C docs clean to clean build intermediates.

## Framework provenance

This manual reuses the publicly available [FeeRTOS personal documentation adaptation](https://github.com/DasMammut/FeeRTOS/tree/c572776175c8d02c9b63d2b5c51c76867e11dfaf/docs), with its project link adjusted and its AVR assembly listing language removed. The public adaptation supplies the class, typography, table, listing and TikZ helpers. No separate framework license was present in that public revision. The bundled Liberation Sans binaries match the public adaptation and the workstation kit. They retain their [SIL Open Font License and notices](framework/fonts/LICENSE.txt). Latin Modern Mono is supplied by TeX Live.

The reviewed FeeFS baseline contains no repository license file. The C sources identify their standard-library dependencies and the project headers. No third-party implementation files or build-time dependency manifests were identified.
