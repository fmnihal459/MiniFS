from pathlib import Path

from filesystem.minifs import MiniFS


test_disk = Path("storage/rename_test.img")
fs = MiniFS(test_disk)

try:
    # Format a separate test filesystem
    fs.format()

    # Create a file and rename it
    fs.create_file("old_file.txt")
    fs.rename_entry("old_file.txt", "new_file.txt")

    entries = fs.list_directory()

    assert any(e["name"] == "new_file.txt" for e in entries)
    assert not any(e["name"] == "old_file.txt" for e in entries)

    print("[PASS] Python file rename")

    # Create a directory and rename it
    fs.create_directory("old_folder")
    fs.rename_entry("old_folder", "new_folder")

    entries = fs.list_directory()

    assert any(
        e["name"] == "new_folder" and e["type"] == "directory"
        for e in entries
    )

    print("[PASS] Python directory rename")

    # Duplicate name should be rejected
    fs.create_file("existing.txt")

    try:
        fs.rename_entry("new_file.txt", "existing.txt")
        raise AssertionError("Duplicate name was accepted")
    except RuntimeError:
        print("[PASS] Duplicate name rejected")

    # Same-name rename should work
    fs.rename_entry("new_file.txt", "new_file.txt")
    print("[PASS] Same-name rename")

    print("\nAll Python rename tests passed!")

finally:
    if test_disk.exists():
        test_disk.unlink()