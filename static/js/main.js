
document.addEventListener("DOMContentLoaded", () => {
    const confirmationForms = document.querySelectorAll(
        "form[data-confirm]"
    );

    if (confirmationForms.length === 0) {
        return;
    }

    const dialog = document.createElement("dialog");
    dialog.className = "confirm-dialog";

    dialog.innerHTML = `
        <div class="confirm-content">
            <div class="confirm-icon">!</div>

            <h2>Are you sure?</h2>

            <p class="confirm-message"></p>

            <div class="confirm-actions">
                <button
                    type="button"
                    class="secondary cancel-confirm"
                >
                    Cancel
                </button>

                <button
                    type="button"
                    class="danger proceed-confirm"
                >
                    Confirm
                </button>
            </div>
        </div>
    `;

    document.body.appendChild(dialog);

    let pendingForm = null;

    const message = dialog.querySelector(".confirm-message");
    const cancelButton = dialog.querySelector(".cancel-confirm");
    const proceedButton = dialog.querySelector(".proceed-confirm");

    confirmationForms.forEach((form) => {
        form.addEventListener("submit", (event) => {
            if (!form.dataset.confirm) {
                return;
            }

            event.preventDefault();

            pendingForm = form;
            message.textContent = form.dataset.confirm;

            if (form.action.includes("/format")) {
                proceedButton.textContent = "Format Filesystem";
            } else {
                proceedButton.textContent = "Delete File";
            }

            dialog.showModal();
        });
    });

    cancelButton.addEventListener("click", () => {
        pendingForm = null;
        dialog.close();
    });

    proceedButton.addEventListener("click", () => {
        if (!pendingForm) {
            return;
        }

        const form = pendingForm;
        pendingForm = null;

        form.removeAttribute("data-confirm");
        dialog.close();

        form.requestSubmit();
    });

    dialog.addEventListener("click", (event) => {
        if (event.target === dialog) {
            pendingForm = null;
            dialog.close();
        }
    });
});
