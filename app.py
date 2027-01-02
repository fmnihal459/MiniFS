
from flask import (
    Flask,
    render_template,
    request,
    redirect,
    url_for,
    flash,
    abort,
)

from filesystem.minifs import MiniFS, FS_TYPE_FILE, FS_TYPE_DIRECTORY


app = Flask(__name__)
app.secret_key = "minifs-development-key"

fs = MiniFS()


@app.route("/")
def index():
    directory_inode = request.args.get("dir", default=0, type=int)

    try:
        current_inode = fs._read_inode(directory_inode)

        if current_inode.type != FS_TYPE_DIRECTORY:
            abort(404)

        entries = fs.list_directory(directory_inode)

        return render_template(
            "index.html",
            entries=entries,
            directory_inode=directory_inode,
        )

    except (RuntimeError, FileNotFoundError) as error:
        return render_template(
            "index.html",
            entries=[],
            directory_inode=directory_inode,
            error=str(error),
        )


@app.route("/format", methods=["POST"])
def format_filesystem():
    try:
        fs.format()
        flash("MiniFS formatted successfully.", "success")
    except RuntimeError as error:
        flash(str(error), "error")

    return redirect(url_for("index"))


@app.route("/create", methods=["POST"])
def create_item():
    name = request.form.get("name", "").strip()
    item_type = request.form.get("type")
    parent_inode = request.form.get(
        "parent_inode", default=0, type=int
    )

    if not name:
        flash("Please enter a name.", "error")
        return redirect(url_for("index", dir=parent_inode))

    try:
        if item_type == "file":
            fs.create_file(name, parent_inode)
            flash(f"Text file '{name}' created.", "success")

        elif item_type == "directory":
            fs.create_directory(name, parent_inode)
            flash(f"Folder '{name}' created.", "success")

        else:
            flash("Invalid item type.", "error")

    except (RuntimeError, ValueError) as error:
        flash(str(error), "error")

    return redirect(url_for("index", dir=parent_inode))


@app.route("/rename", methods=["POST"])
def rename_item():
    parent_inode = request.form.get(
        "parent_inode", default=0, type=int
    )
    inode_num = request.form.get(
        "inode_num", type=int
    )
    new_name = request.form.get("new_name", "").strip()

    if inode_num is None or not new_name:
        flash("Please provide a valid name.", "error")
        return redirect(url_for("index", dir=parent_inode))

    try:
        entries = fs.list_directory(parent_inode)

        target = next(
            (
                entry for entry in entries
                if entry["inode"] == inode_num
            ),
            None,
        )

        if target is None:
            abort(404)

        old_name = target["name"]

        fs.rename_entry(
            old_name,
            new_name,
            parent_inode=parent_inode,
        )

        flash(
            f"'{old_name}' renamed to '{new_name}'.",
            "success",
        )

    except (RuntimeError, ValueError) as error:
        flash(str(error), "error")

    return redirect(url_for("index", dir=parent_inode))



@app.route("/edit/<int:inode_num>", methods=["GET", "POST"])
def edit_file(inode_num):
    parent_inode = request.values.get(
        "parent_inode",
        default=0,
        type=int,
    )

    try:
        entries = fs.list_directory(parent_inode)

        file_entry = next(
            (
                entry for entry in entries
                if entry["inode"] == inode_num
            ),
            None,
        )

        if file_entry is None or file_entry["type"] != "file":
            abort(404)

        if not file_entry["name"].endswith(".txt"):
            abort(404)

        if request.method == "POST":
            content = request.form.get("content", "")
            fs.write_file(inode_num, content)

            flash("File saved successfully.", "success")

        content = fs.read_file(inode_num).decode("utf-8")

        return render_template(
            "edit.html",
            inode_num=inode_num,
            parent_inode=parent_inode,
            content=content,
        )

    except UnicodeDecodeError:
        flash("This file is not valid UTF-8 text.", "error")
        return redirect(url_for("index", dir=parent_inode))

    except RuntimeError as error:
        flash(str(error), "error")
        return redirect(url_for("index", dir=parent_inode))


@app.route(
    "/delete/<int:parent_inode>/<int:inode_num>",
    methods=["POST"],
)
def delete_file(parent_inode, inode_num):
    try:
        entries = fs.list_directory(parent_inode)

        target = next(
            (
                entry for entry in entries
                if entry["inode"] == inode_num
            ),
            None,
        )

        if target is None or target["type"] != "file":
            abort(404)

        fs.delete_file(
            target["name"],
            parent_inode=parent_inode,
        )

        flash(
            f"File '{target['name']}' deleted successfully.",
            "success",
        )

    except RuntimeError as error:
        flash(str(error), "error")

    return redirect(url_for("index", dir=parent_inode))


if __name__ == "__main__":
    app.run(debug=True)
