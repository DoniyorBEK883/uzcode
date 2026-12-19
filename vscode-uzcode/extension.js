const vscode = require('vscode');
const path = require('path');

function activate(context) {
  const buyruq = vscode.commands.registerCommand('uzcode.ishgaTushir', async () => {
    const muharrir = vscode.window.activeTextEditor;
    if (!muharrir || muharrir.document.languageId !== 'uzcode') {
      vscode.window.showWarningMessage("Avval .uz faylini oching.");
      return;
    }
    const hujjat = muharrir.document;
    if (hujjat.isUntitled) {
      vscode.window.showWarningMessage("Avval faylni .uz nom bilan saqlang (Ctrl+S).");
      return;
    }
    await hujjat.save();
    // Oldingi terminal (masalan, ishlab turgan sayt) yopiladi
    vscode.window.terminals.filter(t => t.name === 'UZCODE').forEach(t => t.dispose());
    const terminal = vscode.window.createTerminal({ name: 'UZCODE', cwd: path.dirname(hujjat.fileName) });
    terminal.show(true);
    const sozlama = vscode.workspace.getConfiguration('uzcode').get('buyruq') || 'uzcode';
    terminal.sendText(`${sozlama} "${hujjat.fileName}"`);
  });
  context.subscriptions.push(buyruq);
}

function deactivate() {}
module.exports = { activate, deactivate };
