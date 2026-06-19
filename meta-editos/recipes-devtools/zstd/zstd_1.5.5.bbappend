# Skip file-rdeps QA for the main zstd package
INSANE_SKIP:zstd += "file-rdeps"

python () {
    bb.warn(">>> meta-editos bbappend for zstd IS ACTIVE <<<")
}