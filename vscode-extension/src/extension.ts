import * as vscode from 'vscode';
import * as path from 'path';
import * as cp from 'child_process';

let outputChannel: vscode.OutputChannel;

export function activate(context: vscode.ExtensionContext) {
    outputChannel = vscode.window.createOutputChannel('Astra');
    
    // Register the run command
    context.subscriptions.push(
        vscode.commands.registerCommand('astra.run', runAstraFile)
    );
    
    // Register the build command
    context.subscriptions.push(
        vscode.commands.registerCommand('astra.build', buildAstraProject)
    );
    
    // Register task provider
    context.subscriptions.push(
        vscode.tasks.registerTaskProvider('astra', new AstraTaskProvider())
    );
    
    outputChannel.appendLine('Astra Language extension activated');
}

export function deactivate() {
    if (outputChannel) {
        outputChannel.dispose();
    }
}

async function runAstraFile() {
    const editor = vscode.window.activeTextEditor;
    if (!editor) {
        vscode.window.showErrorMessage('No active Astra file');
        return;
    }
    
    const document = editor.document;
    if (document.languageId !== 'astra') {
        vscode.window.showErrorMessage('Current file is not an Astra file');
        return;
    }
    
    // Save the file first
    await document.save();
    
    const filePath = document.fileName;
    const config = vscode.workspace.getConfiguration('astra');
    let compilerPath = config.get<string>('compilerPath');
    
    if (!compilerPath) {
        compilerPath = 'astra';
    }
    
    const workspaceFolder = vscode.workspace.workspaceFolders?.[0]?.uri.fsPath || path.dirname(filePath);
    
    outputChannel.clear();
    outputChannel.show(true);
    outputChannel.appendLine(`Running: ${filePath}`);
    outputChannel.appendLine('---');
    
    try {
        const result = cp.execSync(`"${compilerPath}" --interpret "${filePath}"`, {
            cwd: workspaceFolder,
            encoding: 'utf8',
            maxBuffer: 10 * 1024 * 1024
        });
        outputChannel.appendLine(result);
    } catch (error: unknown) {
        if (error && typeof error === 'object' && 'stdout' in error) {
            const execError = error as { stdout?: string; stderr?: string; message?: string };
            if (execError.stdout) {
                outputChannel.appendLine(String(execError.stdout));
            }
            if (execError.stderr) {
                outputChannel.appendLine('Errors:');
                outputChannel.appendLine(String(execError.stderr));
            }
        } else if (error instanceof Error) {
            outputChannel.appendLine(`Error: ${error.message}`);
            vscode.window.showErrorMessage(`Failed to run Astra file: ${error.message}`);
        }
    }
}

async function buildAstraProject() {
    const workspaceFolder = vscode.workspace.workspaceFolders?.[0];
    if (!workspaceFolder) {
        vscode.window.showErrorMessage('No workspace folder open');
        return;
    }
    
    const config = vscode.workspace.getConfiguration('astra');
    let compilerPath = config.get<string>('compilerPath');
    
    if (!compilerPath) {
        compilerPath = 'astra';
    }
    
    outputChannel.clear();
    outputChannel.show(true);
    outputChannel.appendLine('Building Astra project...');
    outputChannel.appendLine('---');
    
    try {
        const result = cp.execSync(`"${compilerPath}" --aot .`, {
            cwd: workspaceFolder.uri.fsPath,
            encoding: 'utf8',
            maxBuffer: 10 * 1024 * 1024
        });
        outputChannel.appendLine(result);
        outputChannel.appendLine('Build completed successfully');
        vscode.window.showInformationMessage('Astra build completed successfully');
    } catch (error: unknown) {
        if (error && typeof error === 'object' && 'stderr' in error) {
            const execError = error as { stderr?: string };
            if (execError.stderr) {
                outputChannel.appendLine('Build errors:');
                outputChannel.appendLine(String(execError.stderr));
            }
            vscode.window.showErrorMessage('Build failed. See output for details.');
        } else if (error instanceof Error) {
            vscode.window.showErrorMessage(`Build failed: ${error.message}`);
        }
    }
}

class AstraTaskProvider implements vscode.TaskProvider {
    static TaskType = 'astra';
    
    provideTasks(): vscode.Task[] {
        const config = vscode.workspace.getConfiguration('astra');
        const compilerPath = config.get<string>('compilerPath') || 'astra';
        
        const tasks: vscode.Task[] = [];
        
        // Run task
        const runTask = new vscode.Task(
            { type: 'astra', task: 'run' },
            vscode.TaskScope.Workspace,
            'Run',
            'Astra',
            new vscode.ShellExecution(`${compilerPath} --interpret "\${file}"`)
        );
        runTask.group = vscode.TaskGroup.Test;
        tasks.push(runTask);
        
        // Build task
        const buildTask = new vscode.Task(
            { type: 'astra', task: 'build' },
            vscode.TaskScope.Workspace,
            'Build',
            'Astra',
            new vscode.ShellExecution(`${compilerPath} --aot .`)
        );
        buildTask.group = vscode.TaskGroup.Build;
        tasks.push(buildTask);
        
        return tasks;
    }
    
    resolveTask(task: vscode.Task): vscode.Task | undefined {
        const definition = task.definition as { type: string; task: string; file?: string };
        
        if (definition.type === AstraTaskProvider.TaskType) {
            const config = vscode.workspace.getConfiguration('astra');
            const compilerPath = config.get<string>('compilerPath') || 'astra';
            
            let command: string;
            switch (definition.task) {
                case 'run':
                    const file = definition.file || '${file}';
                    command = `${compilerPath} --interpret "${file}"`;
                    break;
                case 'build':
                    command = `${compilerPath} --aot .`;
                    break;
                default:
                    return undefined;
            }
            
            return new vscode.Task(
                definition,
                task.scope || vscode.TaskScope.Workspace,
                task.name,
                'Astra',
                new vscode.ShellExecution(command)
            );
        }
        
        return undefined;
    }
}
