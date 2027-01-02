
import ctypes
from pathlib import Path


PROJECT_ROOT = Path(__file__).resolve().parent.parent
LIBRARY_PATH = Path(__file__).resolve().parent / "libminifs.so"
DEFAULT_DISK_PATH = PROJECT_ROOT / "storage" / "virtual_disk.img"

FS_TYPE_FILE = 1
FS_TYPE_DIRECTORY = 2

FS_BLOCK_SIZE = 4096
FS_DIRECT_POINTERS = 12
FS_DIRECTORY_ENTRIES_PER_BLOCK = FS_BLOCK_SIZE // 64
FS_MAX_DIRECTORY_ENTRIES = (
    FS_DIRECT_POINTERS * FS_DIRECTORY_ENTRIES_PER_BLOCK
)


class FSInode(ctypes.Structure):
    """Python representation of the C FSInode structure."""

    _fields_ = [
        ("type", ctypes.c_uint8),
        ("flags", ctypes.c_uint8),
        ("permissions", ctypes.c_uint16),
        ("size", ctypes.c_uint64),
        ("created_at", ctypes.c_uint64),
        ("modified_at", ctypes.c_uint64),
        ("direct", ctypes.c_uint32 * 12),
        ("single_indirect", ctypes.c_uint32),
        ("double_indirect", ctypes.c_uint32),
        ("parent_inode", ctypes.c_uint32),
        ("reserved", ctypes.c_uint8 * 36),
    ]


class FSDirectoryEntry(ctypes.Structure):
    """Python representation of a C directory entry."""

    _fields_ = [
        ("inode_num", ctypes.c_uint32),
        ("name", ctypes.c_char * 60),
    ]


assert ctypes.sizeof(FSInode) == 128
assert ctypes.sizeof(FSDirectoryEntry) == 64


class MiniFS:
    """Python interface to the MiniFS C filesystem."""

    def __init__(self, disk_path=DEFAULT_DISK_PATH):
        if not LIBRARY_PATH.exists():
            raise FileNotFoundError(
                f"MiniFS shared library not found: {LIBRARY_PATH}"
            )

        self.lib = ctypes.CDLL(str(LIBRARY_PATH))
        self.disk_path = Path(disk_path).resolve()

        self._configure_functions()

    def _configure_functions(self):
        """Declare C function argument and return types."""

        # Format filesystem
        self.lib.fs_format_filesystem.argtypes = [
            ctypes.c_char_p
        ]
        self.lib.fs_format_filesystem.restype = ctypes.c_int

        # Create file
        self.lib.fs_create_file.argtypes = [
            ctypes.c_char_p,
            ctypes.c_uint32,
            ctypes.c_char_p,
            ctypes.POINTER(ctypes.c_uint32),
        ]
        self.lib.fs_create_file.restype = ctypes.c_int

        # Read inode
        self.lib.fs_read_inode.argtypes = [
            ctypes.c_char_p,
            ctypes.c_uint32,
            ctypes.POINTER(FSInode),
        ]
        self.lib.fs_read_inode.restype = ctypes.c_int

        # Write file
        self.lib.fs_write_file.argtypes = [
            ctypes.c_char_p,
            ctypes.c_uint32,
            ctypes.c_void_p,
            ctypes.c_size_t,
        ]
        self.lib.fs_write_file.restype = ctypes.c_int

        # Read file
        self.lib.fs_read_file.argtypes = [
            ctypes.c_char_p,
            ctypes.c_uint32,
            ctypes.c_void_p,
            ctypes.c_size_t,
        ]
        self.lib.fs_read_file.restype = ctypes.c_int

        # Delete file
        self.lib.fs_delete_file.argtypes = [
            ctypes.c_char_p,
            ctypes.c_uint32,
            ctypes.c_char_p,
        ]
        self.lib.fs_delete_file.restype = ctypes.c_int

        # Allocate inode
        self.lib.fs_allocate_inode.argtypes = [
            ctypes.c_char_p,
            ctypes.c_uint8,
            ctypes.c_uint32,
            ctypes.POINTER(ctypes.c_uint32),
        ]
        self.lib.fs_allocate_inode.restype = ctypes.c_int

        # Free inode
        self.lib.fs_free_inode.argtypes = [
            ctypes.c_char_p,
            ctypes.c_uint32,
        ]
        self.lib.fs_free_inode.restype = ctypes.c_int

        # Add directory entry
        self.lib.fs_add_directory_entry.argtypes = [
            ctypes.c_char_p,
            ctypes.c_uint32,
            ctypes.c_char_p,
            ctypes.c_uint32,
        ]
        self.lib.fs_add_directory_entry.restype = ctypes.c_int

        # Rename directory entry
        self.lib.fs_rename_directory_entry.argtypes = [
            ctypes.c_char_p,
            ctypes.c_uint32,
            ctypes.c_char_p,
            ctypes.c_char_p,
        ]
        self.lib.fs_rename_directory_entry.restype = ctypes.c_int

        # List directory
        self.lib.fs_list_directory.argtypes = [
            ctypes.c_char_p,
            ctypes.c_uint32,
            ctypes.POINTER(FSDirectoryEntry),
            ctypes.c_uint32,
            ctypes.POINTER(ctypes.c_uint32),
        ]
        self.lib.fs_list_directory.restype = ctypes.c_int

    def _disk_path(self):
        """Return the disk path in C-compatible format."""
        return str(self.disk_path).encode("utf-8")

    def format(self):
        """Format the configured virtual disk."""
        self.disk_path.parent.mkdir(parents=True, exist_ok=True)

        result = self.lib.fs_format_filesystem(
            self._disk_path()
        )

        if result != 0:
            raise RuntimeError("Failed to format MiniFS.")

        return True

    def create_file(self, name, parent_inode=0):
        """Create a text file and return its inode number."""

        if not isinstance(name, str) or not name.endswith(".txt"):
            raise ValueError("Only .txt files are supported.")

        if (
            not name
            or len(name.encode("utf-8")) > 59
            or "/" in name
            or "\0" in name
        ):
            raise ValueError("Invalid filename.")

        inode = ctypes.c_uint32()

        result = self.lib.fs_create_file(
            self._disk_path(),
            parent_inode,
            name.encode("utf-8"),
            ctypes.byref(inode),
        )

        if result != 0:
            raise RuntimeError(f"Failed to create file: {name}")

        return inode.value

    def _read_inode(self, inode_num):
        """Read inode metadata from the C filesystem."""
        inode = FSInode()

        result = self.lib.fs_read_inode(
            self._disk_path(),
            inode_num,
            ctypes.byref(inode),
        )

        if result != 0:
            raise RuntimeError(
                f"Failed to read inode: {inode_num}"
            )

        return inode

    def get_file_size(self, inode_num):
        """Return the file size using inode metadata."""
        inode = self._read_inode(inode_num)

        if inode.type != FS_TYPE_FILE:
            raise FileNotFoundError(
                f"Inode {inode_num} is not a regular file."
            )

        return inode.size

    def write_file(self, inode_num, data):
        """Write or replace file contents."""
        if isinstance(data, str):
            data = data.encode("utf-8")
        elif not isinstance(data, bytes):
            data = bytes(data)

        if data:
            buffer = ctypes.create_string_buffer(
                data, len(data)
            )
            data_pointer = ctypes.cast(
                buffer, ctypes.c_void_p
            )
        else:
            buffer = None
            data_pointer = None

        result = self.lib.fs_write_file(
            self._disk_path(),
            inode_num,
            data_pointer,
            len(data),
        )

        if result != 0:
            raise RuntimeError(
                f"Failed to write inode: {inode_num}"
            )

        return True

    def read_file(self, inode_num):
        """Read the complete file using its inode size."""
        inode = self._read_inode(inode_num)

        if inode.type != FS_TYPE_FILE:
            raise FileNotFoundError(
                f"Inode {inode_num} is not a regular file."
            )

        size = inode.size

        if size == 0:
            return b""

        buffer = ctypes.create_string_buffer(size)

        result = self.lib.fs_read_file(
            self._disk_path(),
            inode_num,
            buffer,
            size,
        )

        if result != 0:
            raise RuntimeError(
                f"Failed to read inode: {inode_num}"
            )

        return buffer.raw[:size]

    def delete_file(self, name, parent_inode=0):
        """Delete a file and release its allocated storage."""
        result = self.lib.fs_delete_file(
            self._disk_path(),
            parent_inode,
            name.encode("utf-8"),
        )

        if result != 0:
            raise RuntimeError(f"Failed to delete file: {name}")

        return True


    def rename_entry(self, old_name, new_name, parent_inode=0):
        """Rename a file or directory inside its parent directory."""

        for name in (old_name, new_name):
            if (
                not isinstance(name, str)
                or not name
                or len(name.encode("utf-8")) > 59
                or "/" in name
                or "\0" in name
            ):
                raise ValueError("Invalid filename.")

        entries = self.list_directory(parent_inode)

        target = next(
            (entry for entry in entries if entry["name"] == old_name),
            None,
        )

        if target is None:
            raise RuntimeError(f"Entry not found: {old_name}")

        if target["type"] == "file" and not new_name.endswith(".txt"):
            raise ValueError("Only .txt files are supported.")

        result = self.lib.fs_rename_directory_entry(
            self._disk_path(),
            parent_inode,
            old_name.encode("utf-8"),
            new_name.encode("utf-8"),
        )

        if result != 0:
            raise RuntimeError(
                f"Failed to rename '{old_name}' to '{new_name}'. "
                "The entry may not exist or the new name may already be in use."
            )

        return True

    def create_directory(self, name, parent_inode=0):
        """Create a directory and return its inode number."""

        if (
            not isinstance(name, str)
            or not name
            or len(name.encode("utf-8")) > 59
            or "/" in name
            or "\0" in name
        ):
            raise ValueError("Invalid directory name.")

        inode = ctypes.c_uint32()

        result = self.lib.fs_allocate_inode(
            self._disk_path(),
            FS_TYPE_DIRECTORY,
            parent_inode,
            ctypes.byref(inode),
        )

        if result != 0:
            raise RuntimeError(
                f"Failed to allocate directory inode: {name}"
            )

        result = self.lib.fs_add_directory_entry(
            self._disk_path(),
            parent_inode,
            name.encode("utf-8"),
            inode.value,
        )

        if result != 0:
            self.lib.fs_free_inode(
                self._disk_path(),
                inode.value,
            )
            raise RuntimeError(
                f"Failed to add directory: {name}"
            )

        return inode.value

    def list_directory(self, inode_num=0):
        """Return active entries inside a directory."""

        entries = (
            FSDirectoryEntry * FS_MAX_DIRECTORY_ENTRIES
        )()

        count = ctypes.c_uint32()

        result = self.lib.fs_list_directory(
            self._disk_path(),
            inode_num,
            entries,
            FS_MAX_DIRECTORY_ENTRIES,
            ctypes.byref(count),
        )

        if result != 0:
            raise RuntimeError(
                f"Failed to list directory: {inode_num}"
            )

        result_entries = []

        for i in range(count.value):
            entry = entries[i]
            child_inode = self._read_inode(entry.inode_num)

            if child_inode.type == FS_TYPE_FILE:
                entry_type = "file"
            elif child_inode.type == FS_TYPE_DIRECTORY:
                entry_type = "directory"
            else:
                entry_type = "unknown"

            result_entries.append({
                "name": entry.name.decode("utf-8"),
                "inode": entry.inode_num,
                "type": entry_type,
                "size": child_inode.size,
            })

        return result_entries
