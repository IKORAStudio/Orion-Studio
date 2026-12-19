import * as vscode from "vscode";

function getIndentSize(): number {
    const configured = vscode.workspace.getConfiguration("orion.format").get<number>("indentSize", 4);
    return Math.min(8, Math.max(1, Math.floor(configured)));
}

/**
 * Counts braces outside quoted strings and comments.
 * This intentionally remains a lightweight formatter, not a full Orion parser.
 */
function braceDelta(line: string, inBlockComment: boolean): { delta: number; inBlockComment: boolean } {
    let delta = 0;
    let inString: "'" | '"' | null = null;
    let escaped = false;
    let blockComment = inBlockComment;

    for (let i = 0; i < line.length; i++) {
        const ch = line[i];
        const next = line[i + 1];

        if (blockComment) {
            if (ch === "*" && next === "/") {
                blockComment = false;
                i++;
            }
            continue;
        }

        if (inString) {
            if (escaped) {
                escaped = false;
            } else if (ch === "\\") {
                escaped = true;
            } else if (ch === inString) {
                inString = null;
            }
            continue;
        }

        if (ch === "/" && next === "/") {
            break;
        }
        if (ch === "/" && next === "*") {
            blockComment = true;
            i++;
            continue;
        }
        if (ch === '"' || ch === "'") {
            inString = ch;
            continue;
        }
        if (ch === "{") {
            delta++;
        } else if (ch === "}") {
            delta--;
        }
    }

    return { delta, inBlockComment: blockComment };
}

function isClosingBraceLine(line: string): boolean {
    return /^\s*}/.test(line);
}

function formatOrionText(document: vscode.TextDocument): string {
    const indentSize = getIndentSize();
    const indentUnit = " ".repeat(indentSize);
    const sourceLines = document.getText().replace(/\r\n/g, "\n").split("\n");
    const output: string[] = [];

    let depth = 0;
    let inBlockComment = false;

    for (const originalLine of sourceLines) {
        const trimmed = originalLine.trim();

        // Keep empty lines empty. They do not change indentation depth.
        if (trimmed.length === 0) {
            output.push("");
            continue;
        }

        // A closing brace belongs to the parent scope.
        const leadingDepth = Math.max(0, depth - (isClosingBraceLine(trimmed) ? 1 : 0));
        output.push(indentUnit.repeat(leadingDepth) + trimmed);

        const result = braceDelta(trimmed, inBlockComment);
        depth = Math.max(0, depth + result.delta);
        inBlockComment = result.inBlockComment;
    }

    // Avoid accumulating many empty lines at EOF.
    while (output.length > 1 && output[output.length - 1] === "" && output[output.length - 2] === "") {
        output.pop();
    }

    let formatted = output.join("\n");
    const insertFinalNewline = vscode.workspace
        .getConfiguration("orion.format")
        .get<boolean>("insertFinalNewline", true);

    if (insertFinalNewline && !formatted.endsWith("\n")) {
        formatted += "\n";
    }
    if (!insertFinalNewline) {
        formatted = formatted.replace(/\n+$/, "");
    }
    return formatted;
}

export function activate(context: vscode.ExtensionContext): void {
    const formatter: vscode.DocumentFormattingEditProvider = {
        provideDocumentFormattingEdits(document: vscode.TextDocument): vscode.TextEdit[] {
            if (document.languageId !== "orion") {
                return [];
            }

            const formatted = formatOrionText(document);
            const fullRange = new vscode.Range(
                document.positionAt(0),
                document.positionAt(document.getText().length)
            );
            return [vscode.TextEdit.replace(fullRange, formatted)];
        }
    };

    context.subscriptions.push(
        vscode.languages.registerDocumentFormattingEditProvider(
            { language: "orion", scheme: "file" },
            formatter
        )
    );

    context.subscriptions.push(
        vscode.commands.registerCommand("orion.formatDocument", async () => {
            const editor = vscode.window.activeTextEditor;
            if (!editor || editor.document.languageId !== "orion") {
                vscode.window.showInformationMessage("Buka file .orion terlebih dahulu.");
                return;
            }
            await vscode.commands.executeCommand("editor.action.formatDocument");
        })
    );
}

export function deactivate(): void {
    // No resources to dispose manually.
}
