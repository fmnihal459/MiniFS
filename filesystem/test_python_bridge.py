
from pathlib import Path

from filesystem.minifs import MiniFS


TEST_DISK = (
    Path(__file__).resolve().parent.parent
    / "storage"
    / "python_bridge_test.img"
)


def main():
    fs = MiniFS(TEST_DISK)

    print("\nMiniFS Python-C Integration Test")
    print("--------------------------------")

    # 1. Format filesystem
    fs.format()
    print("[PASS] Filesystem formatting")

    # 2. Create and test a large file
    inode = fs.create_file("large.txt")

    original_data = bytes(range(256)) * 20480
    fs.write_file(inode, original_data)

    assert fs.get_file_size(inode) == len(original_data)
    assert fs.read_file(inode) == original_data

    print("[PASS] Large file creation, writing, and reading (5 MiB)")

    # 3. Replace large file with smaller content
    replacement_data = b"MiniFS replacement test"

    fs.write_file(inode, replacement_data)

    assert fs.read_file(inode) == replacement_data
    assert fs.get_file_size(inode) == len(replacement_data)

    print("[PASS] Large-to-small file replacement")

    # 4. Test empty file
    empty_inode = fs.create_file("empty.txt")

    fs.write_file(empty_inode, b"")

    assert fs.read_file(empty_inode) == b""
    assert fs.get_file_size(empty_inode) == 0

    print("[PASS] Empty file writing and reading")

    # 5. Create directories
    documents_inode = fs.create_directory("documents")
    projects_inode = fs.create_directory(
        "projects",
        parent_inode=documents_inode,
    )

    print("[PASS] Root and nested directory creation")

    # 6. Create a file inside the nested directory
    nested_file_inode = fs.create_file(
        "notes.txt",
        parent_inode=projects_inode,
    )

    nested_data = "This file is stored inside MiniFS nested folders."

    fs.write_file(nested_file_inode, nested_data)

    assert fs.read_file(nested_file_inode).decode("utf-8") == nested_data

    print("[PASS] File creation and writing inside nested directory")

    # 7. Verify root directory listing
    root_entries = fs.list_directory(0)

    root_names = {entry["name"] for entry in root_entries}

    assert "documents" in root_names
    assert "large.txt" in root_names
    assert "empty.txt" in root_names

    documents_entry = next(
        entry for entry in root_entries
        if entry["name"] == "documents"
    )

    assert documents_entry["type"] == "directory"

    print("[PASS] Root directory listing")

    # 8. Verify nested directory listing
    documents_entries = fs.list_directory(documents_inode)

    assert len(documents_entries) == 1
    assert documents_entries[0]["name"] == "projects"
    assert documents_entries[0]["type"] == "directory"

    projects_entries = fs.list_directory(projects_inode)

    assert len(projects_entries) == 1
    assert projects_entries[0]["name"] == "notes.txt"
    assert projects_entries[0]["type"] == "file"
    assert projects_entries[0]["size"] == len(nested_data.encode("utf-8"))

    print("[PASS] Nested directory listing and metadata")

    # 9. Verify empty directory listing
    empty_dir_inode = fs.create_directory("empty_folder")

    assert fs.list_directory(empty_dir_inode) == []

    print("[PASS] Empty directory listing")

    # 10. Delete files
    fs.delete_file("large.txt")
    fs.delete_file("empty.txt")
    fs.delete_file("notes.txt", parent_inode=projects_inode)

    assert fs.list_directory(projects_inode) == []

    print("[PASS] File deletion and directory listing updates")

    # 11. Verify deleted files no longer appear in root
    final_root_entries = fs.list_directory(0)
    final_root_names = {
        entry["name"] for entry in final_root_entries
    }

    assert "large.txt" not in final_root_names
    assert "empty.txt" not in final_root_names
    assert "documents" in final_root_names
    assert "empty_folder" in final_root_names

    print("[PASS] Final directory consistency")

    print("--------------------------------")
    print("ALL PYTHON-C INTEGRATION TESTS PASSED")


if __name__ == "__main__":
    main()
