# 7-Zip

Opens, extracts and makes `.7z` and `.zip` archives. It also extracts `.xz`, `.lzma` and split (`.001`) files. It is installed with its setup,
`7Zip-Setup.bxe`, and removed with [Add / Remove Programs](Applications.md#addremove). TightOS has no archive functions of its own without it.

## In Explore and on the desktop

Right click files or directories, and open *7-Zip*:

| Item | What it does |
|---|---|
| Extract here | Extracts into the directory that the archive is in |
| Extract to its own directory | Into a new directory with the name of the archive |
| Extract to... | Asks for the directory |
| Add to zip..., Add to 7z... | Makes an archive of what is selected, with [a few choices](#making-an-archive) |

Drag with the right button and drop on a directory, and *7-Zip* in the menu offers the same there: *Extract here*, *Extract to its own directory
here*, *Add to zip here* and *Add to 7z here*.

## Making an archive

A name is suggested. *Format* is 7z or zip, and *Compression level* goes from *Store*, which does not compress, to *Ultra*, the smallest and
slowest. A `.7z` archive can have a password, which also hides the names in it.

## The form

A double click on an archive opens it. A double click on a directory goes into it, on a file extracts and opens it. *Extract* takes what is
selected, or everything. Files can be dragged out, and dropped on the form to add them.

- Files are added to the top directory of a `.7z` archive. Nothing can be added to a `.zip` archive that exists.
- A `.zip` file with a password can not be opened.

## In the shell

`7z` is the command line of 7-Zip, the reduced one of the [LZMA SDK](https://www.7-zip.org/sdk.html), for `.7z`, `.xz`, `.lzma` and split files:

```
7z a Backup.7z Documents
7z l Backup.7z
7z x Backup.7z -oRestored
```

`7zip` has these, for batch files and menus:

```
7zip [archive]
7zip /extract [/into <directory>] [/folder] [/ask] <archives...>
7zip /add 7z|zip [/into <directory>] [/now] <files...>
```

`/now` does not ask for the name.
