"use strict";
var __createBinding = (this && this.__createBinding) || (Object.create ? (function(o, m, k, k2) {
    if (k2 === undefined) k2 = k;
    var desc = Object.getOwnPropertyDescriptor(m, k);
    if (!desc || ("get" in desc ? !m.__esModule : desc.writable || desc.configurable)) {
      desc = { enumerable: true, get: function() { return m[k]; } };
    }
    Object.defineProperty(o, k2, desc);
}) : (function(o, m, k, k2) {
    if (k2 === undefined) k2 = k;
    o[k2] = m[k];
}));
var __setModuleDefault = (this && this.__setModuleDefault) || (Object.create ? (function(o, v) {
    Object.defineProperty(o, "default", { enumerable: true, value: v });
}) : function(o, v) {
    o["default"] = v;
});
var __importStar = (this && this.__importStar) || (function () {
    var ownKeys = function(o) {
        ownKeys = Object.getOwnPropertyNames || function (o) {
            var ar = [];
            for (var k in o) if (Object.prototype.hasOwnProperty.call(o, k)) ar[ar.length] = k;
            return ar;
        };
        return ownKeys(o);
    };
    return function (mod) {
        if (mod && mod.__esModule) return mod;
        var result = {};
        if (mod != null) for (var k = ownKeys(mod), i = 0; i < k.length; i++) if (k[i] !== "default") __createBinding(result, mod, k[i]);
        __setModuleDefault(result, mod);
        return result;
    };
})();
Object.defineProperty(exports, "__esModule", { value: true });
exports.activate = activate;
exports.deactivate = deactivate;
const vscode = __importStar(require("vscode"));
function getIndentSize() {
    const configured = vscode.workspace.getConfiguration("orion.format").get("indentSize", 4);
    return Math.min(8, Math.max(1, Math.floor(configured)));
}
/**
 * Counts braces outside quoted strings and comments.
 * This intentionally remains a lightweight formatter, not a full Orion parser.
 */
function braceDelta(line, inBlockComment) {
    let delta = 0;
    let inString = null;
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
            }
            else if (ch === "\\") {
                escaped = true;
            }
            else if (ch === inString) {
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
        }
        else if (ch === "}") {
            delta--;
        }
    }
    return { delta, inBlockComment: blockComment };
}
function isClosingBraceLine(line) {
    return /^\s*}/.test(line);
}
function formatOrionText(document) {
    const indentSize = getIndentSize();
    const indentUnit = " ".repeat(indentSize);
    const sourceLines = document.getText().replace(/\r\n/g, "\n").split("\n");
    const output = [];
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
        .get("insertFinalNewline", true);
    if (insertFinalNewline && !formatted.endsWith("\n")) {
        formatted += "\n";
    }
    if (!insertFinalNewline) {
        formatted = formatted.replace(/\n+$/, "");
    }
    return formatted;
}
function activate(context) {
    const formatter = {
        provideDocumentFormattingEdits(document) {
            if (document.languageId !== "orion") {
                return [];
            }
            const formatted = formatOrionText(document);
            const fullRange = new vscode.Range(document.positionAt(0), document.positionAt(document.getText().length));
            return [vscode.TextEdit.replace(fullRange, formatted)];
        }
    };
    context.subscriptions.push(vscode.languages.registerDocumentFormattingEditProvider({ language: "orion", scheme: "file" }, formatter));
    context.subscriptions.push(vscode.commands.registerCommand("orion.formatDocument", async () => {
        const editor = vscode.window.activeTextEditor;
        if (!editor || editor.document.languageId !== "orion") {
            vscode.window.showInformationMessage("Buka file .orion terlebih dahulu.");
            return;
        }
        await vscode.commands.executeCommand("editor.action.formatDocument");
    }));
}
function deactivate() {
    // No resources to dispose manually.
}
//# sourceMappingURL=extension.js.map