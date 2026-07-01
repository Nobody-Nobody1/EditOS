# EditOS Package Template

This directory provides a ready-to-copy template for creating new EditOS packages.
To create a new package, duplicate this folder and modify the contents as needed.
---

## 📦 Package Layout

Each package follows this structure:

- package-name/
- ├── manifest.txt
- └── userspace/
- ├── bin/
- │   └── program-name
- ├── lib/
- └── share/

- You may delete `lib/` or `share/` if your package does not use them.
---

## 📄 manifest.txt

- The `manifest.txt` file lists every file your package installs into the EditOS root filesystem.

- Example:
- /userspace/bin/program-name

- Every path must:
- start with `/`
- match the directory structure inside `userspace/`
- be listed one file per line
- This file is used by `pkg-build.sh` to install and remove packages cleanly.
---

## 🧪 Program Template

- Inside `userspace/bin/` you will find:

- program-name
- This is a placeholder script:

- #!/bin/sh
- echo "program-name: placeholder program from package template"

- Rename this file to your actual program name and update `manifest.txt` accordingly.
- Make sure your program is executable:
- chmod +x userspace/bin/<your-program>
---

## 🚀 Creating a New Package

- 1. Copy the template:
- cp -r templates/package-template my-package

- 2. Rename the program:
- mv my-package/userspace/bin/program-name my-package/userspace/bin/<your-program>

- 3. Update `manifest.txt`:
- /userspace/bin/<your-program>

4. (Optional) Add libraries or shared data under `lib/` or `share/`.
---

## 📦 Building a Package Tarball

- Packages are installed using tarballs. Create one like this:
- tar -czf my-package.tar.gz -C my-package

- This produces:
- my-package.tar.gz
---

## 📥 Installing the Package

- Use the Makefile target:
- make pkg PKG=my-package
- 
- This runs:
- tools/pkg-build.sh add my-package
- 
---

## ❌ Removing the Package

- make pkg-remove PKG=my-package
---

## 📋 Listing Installed Packages

- make pkg-list
---

## 📝 Notes

- All package files are installed under `/userspace/` inside the EditOS rootfs.
- `manifest.txt` must accurately list every installed file.
- Packages should not overwrite system files unless intentionally designed to.
---