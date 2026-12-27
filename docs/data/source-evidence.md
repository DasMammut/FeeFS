# Source evidence map

Baseline [434446c](https://github.com/DasMammut/FeeFS/tree/434446cbc03abc456544163754954f6cf73d2163).
Line numbers refer to that revision. See the verification record for host observations.
The contribution statement is supplied directly by Andreas Fanninger.

| Topic | Source anchor | Implementation evidence |
| --- | --- | --- |
| Modules and public surfaces | [fs.h](https://github.com/DasMammut/FeeFS/blob/434446cbc03abc456544163754954f6cf73d2163/fs.h), [rfs.h](https://github.com/DasMammut/FeeFS/blob/434446cbc03abc456544163754954f6cf73d2163/rfs.h), [fsm.c](https://github.com/DasMammut/FeeFS/blob/434446cbc03abc456544163754954f6cf73d2163/fsm.c), [README.md](https://github.com/DasMammut/FeeFS/blob/434446cbc03abc456544163754954f6cf73d2163/README.md) | Header declarations, ownership promises and demonstration build. Definitions govern edge cases. |
| Runtime state and image layouts | [fs.c:7–51](https://github.com/DasMammut/FeeFS/blob/434446cbc03abc456544163754954f6cf73d2163/fs.c#L7-L51),1782–1789, [rfs.c:5–18](https://github.com/DasMammut/FeeFS/blob/434446cbc03abc456544163754954f6cf73d2163/rfs.c#L5-L18), both headers | Packed types, relative image addresses, native scalar copies, C heap objects and singleton state. |
| Format and mount | [fs.c:78–195](https://github.com/DasMammut/FeeFS/blob/434446cbc03abc456544163754954f6cf73d2163/fs.c#L78-L195) | Fixed initial root, writable backing array, physical chain, totals, no caller-supplied mount length. |
| Enumeration and names | [fs.c:197–327](https://github.com/DasMammut/FeeFS/blob/434446cbc03abc456544163754954f6cf73d2163/fs.c#L197-L327),903–1003 | Hidden parent flags, visible ordinal IDs, byte-wise matching, NUL across chain boundaries. |
| Directory creation and parent cache | [fs.c:329–425](https://github.com/DasMammut/FeeFS/blob/434446cbc03abc456544163754954f6cf73d2163/fs.c#L329-L425),1143–1173 | Parent grows first, then child allocated. Child's cached size/count updated by scanning its parent. |
| Directory deletion | [fs.c:427–580](https://github.com/DasMammut/FeeFS/blob/434446cbc03abc456544163754954f6cf73d2163/fs.c#L427-L580) | Preflight subtree, depth guard, parent backlinks, postorder release, record compaction. |
| File load/create/edit/delete | [fs.c:582–888](https://github.com/DasMammut/FeeFS/blob/434446cbc03abc456544163754954f6cf73d2163/fs.c#L582-L888) | Image size includes name. Load allocates separate outputs. Create allocates item first. Edit retains start. Check error ordering and cleanup. |
| FS path lookup | [fs.c:892–901](https://github.com/DasMammut/FeeFS/blob/434446cbc03abc456544163754954f6cf73d2163/fs.c#L892-L901),1126–1141,1199–1221 | Duplicated input, slash tokenization, 32 folder components, lookup from root. |
| Logical I/O | [fs.c:1005–1124](https://github.com/DasMammut/FeeFS/blob/434446cbc03abc456544163754954f6cf73d2163/fs.c#L1005-L1124),1175–1197 | Stream offset after name, chain translation, capacity preflight for writes, bounded traversals. |
| Allocation | [fs.c:1223–1449](https://github.com/DasMammut/FeeFS/blob/434446cbc03abc456544163754954f6cf73d2163/fs.c#L1223-L1449) | Coalescing precedes best-fit scan, then repeated largest-region scans. Append preflights and may absorb more capacity than requested. |
| Freeing and shrinking | [fs.c:1451–1780](https://github.com/DasMammut/FeeFS/blob/434446cbc03abc456544163754954f6cf73d2163/fs.c#L1451-L1780) | Full chain free, trim from total usable capacity, physical neighbor coalescing, preceding slack recovery. |
| RFS path and CWD | [rfs.c:5–167](https://github.com/DasMammut/FeeFS/blob/434446cbc03abc456544163754954f6cf73d2163/rfs.c#L5-L167) | Lexical dot handling, split after normalization, heap-owned CWD, independent of mount. |
| Open, buffering and lifecycle | [rfs.c:169–283](https://github.com/DasMammut/FeeFS/blob/434446cbc03abc456544163754954f6cf73d2163/rfs.c#L169-L283), rfs.h | Mode validation, create-before-load, snapshots, offset I/O, heap growth, name-based flush and unconditional close cleanup. |

## API inventory

All 27 declarations have definitions in the corresponding C file.

- fs.h (11) — FS_formatDrive, FS_mountDrive, FS_getItemCount, FS_nameByID, FS_isItemFolderByID, FS_createFolder, FS_deleteFolder, FS_loadFile, FS_createFile, FS_editFile, FS_deleteFile.
- rfs.h (16) — RFS_reset, RFS_changeDir, RFS_getWorkingDir, RFS_getItemCount, RFS_nameByID, RFS_isItemFolderByID, RFS_createFolder, RFS_deleteFolder, RFS_deleteFile, RFS_openFile, RFS_readFile, RFS_writeFile, RFS_resizeFile, RFS_fileSize, RFS_flushFile, RFS_closeFile.
- Types — EFS_ERROR / TFS_ERROR, SFS_FILE / TFS_FILE, ERFS_MODE / TRFS_MODE, SRFS_FILE / TRFS_FILE.
- Public macros — FS_H and RFS_H are include guards. Build-time settings are private source constants. There are no public feature toggles.
