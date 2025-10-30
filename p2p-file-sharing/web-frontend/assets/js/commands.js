// Commands JavaScript for P2P File Sharing System

class CommandManager {
    constructor() {
        this.commandHistory = [];
        this.currentCommand = null;
        this.commandQueue = [];
        this.isExecuting = false;
        this.initializeCommands();
    }
    
    initializeCommands() {
        this.setupEventListeners();
        this.defineCommands();
    }
    
    setupEventListeners() {
        // Listen for command execution events
        document.addEventListener('executeStep', (event) => {
            this.executeStepCommands(event.detail.stepId, event.detail.actions);
        });
        
        // Listen for system events
        document.addEventListener('systemEvent', (event) => {
            this.handleSystemEvent(event.detail);
        });
    }
    
    defineCommands() {
        this.commands = {
            start_client: {
                name: 'Start Client',
                description: 'Initialize P2P client application',
                execute: () => this.startClient(),
                validate: () => this.validateClientStart()
            },
            connect_tracker: {
                name: 'Connect to Tracker',
                description: 'Establish connection to tracker server',
                execute: () => this.connectToTracker(),
                validate: () => this.validateTrackerConnection()
            },
            login_user: {
                name: 'Login User',
                description: 'Authenticate user with tracker',
                execute: () => this.loginUser(),
                validate: () => this.validateUserLogin()
            },
            create_user: {
                name: 'Create User',
                description: 'Create new user account',
                execute: () => this.createUser(),
                validate: () => this.validateUserCreation()
            },
            start_peer_server: {
                name: 'Start Peer Server',
                description: 'Start local peer server for file sharing',
                execute: () => this.startPeerServer(),
                validate: () => this.validatePeerServer()
            },
            join_group: {
                name: 'Join Group',
                description: 'Join an existing sharing group',
                execute: () => this.joinGroup(),
                validate: () => this.validateGroupJoin()
            },
            create_group: {
                name: 'Create Group',
                description: 'Create a new sharing group',
                execute: () => this.createGroup(),
                validate: () => this.validateGroupCreation()
            },
            upload_file: {
                name: 'Upload File',
                description: 'Upload file to sharing group',
                execute: (params) => this.uploadFile(params),
                validate: (params) => this.validateFileUpload(params)
            },
            download_file: {
                name: 'Download File',
                description: 'Download file from peers',
                execute: (params) => this.downloadFile(params),
                validate: (params) => this.validateFileDownload(params)
            },
            list_files: {
                name: 'List Files',
                description: 'List available files in group',
                execute: () => this.listFiles(),
                validate: () => this.validateFileList()
            }
        };
    }
    
    async executeStepCommands(stepId, actions) {
        this.log(`Executing step: ${stepId}`);
        
        for (const action of actions) {
            try {
                await this.executeCommand(action);
            } catch (error) {
                this.log(`Command ${action} failed: ${error.message}`, 'error');
                this.dispatchStepFailed(stepId, error.message);
                return;
            }
        }
        
        this.dispatchStepCompleted(stepId);
    }
    
    async executeCommand(commandName, params = {}) {
        const command = this.commands[commandName];
        if (!command) {
            throw new Error(`Unknown command: ${commandName}`);
        }
        
        // Validate command
        if (!command.validate(params)) {
            throw new Error(`Command validation failed: ${commandName}`);
        }
        
        this.log(`Executing command: ${command.name}`);
        this.currentCommand = commandName;
        
        try {
            const result = await command.execute(params);
            this.commandHistory.push({
                command: commandName,
                params,
                result,
                timestamp: new Date(),
                status: 'success'
            });
            
            this.log(`Command completed: ${command.name}`, 'success');
            return result;
        } catch (error) {
            this.commandHistory.push({
                command: commandName,
                params,
                error: error.message,
                timestamp: new Date(),
                status: 'failed'
            });
            
            this.log(`Command failed: ${command.name} - ${error.message}`, 'error');
            throw error;
        } finally {
            this.currentCommand = null;
        }
    }
    
    // Command implementations
    async startClient() {
        this.log('Starting P2P client...');
        
        // Simulate client startup
        await this.simulateDelay(1000);
        
        // Update system status
        this.updateSystemStatus({
            clientStarted: true,
            clientPort: 9090
        });
        
        this.log('P2P client started successfully', 'success');
        return { status: 'started', port: 9090 };
    }
    
    async connectToTracker() {
        this.log('Connecting to tracker server...');
        
        // Simulate connection
        await this.simulateDelay(1500);
        
        // Update system status
        this.updateSystemStatus({
            trackerConnected: true,
            trackerHost: 'localhost',
            trackerPort: 8080
        });
        
        this.log('Connected to tracker server', 'success');
        return { status: 'connected', host: 'localhost', port: 8080 };
    }
    
    async loginUser() {
        this.log('Authenticating user...');
        
        // Simulate authentication
        await this.simulateDelay(800);
        
        // Update system status
        this.updateSystemStatus({
            authenticated: true,
            userId: 'user123',
            sessionId: 'session_abc123'
        });
        
        this.log('User authenticated successfully', 'success');
        return { status: 'authenticated', userId: 'user123' };
    }
    
    async createUser() {
        this.log('Creating new user account...');
        
        // Simulate user creation
        await this.simulateDelay(1000);
        
        this.log('User account created successfully', 'success');
        return { status: 'created' };
    }
    
    async startPeerServer() {
        this.log('Starting peer server...');
        
        // Simulate server startup
        await this.simulateDelay(1200);
        
        // Update system status
        this.updateSystemStatus({
            peerServerRunning: true,
            peerPort: 9090
        });
        
        this.log('Peer server started successfully', 'success');
        return { status: 'started', port: 9090 };
    }
    
    async joinGroup() {
        this.log('Joining sharing group...');
        
        // Simulate group join
        await this.simulateDelay(600);
        
        // Update system status
        this.updateSystemStatus({
            groupJoined: true,
            groupId: 'group1'
        });
        
        this.log('Joined group successfully', 'success');
        return { status: 'joined', groupId: 'group1' };
    }
    
    async createGroup() {
        this.log('Creating new sharing group...');
        
        // Simulate group creation
        await this.simulateDelay(800);
        
        this.log('Group created successfully', 'success');
        return { status: 'created' };
    }
    
    async uploadFile(params) {
        const { file, group } = params;
        this.log(`Uploading file: ${file} to group: ${group}`);
        
        // Simulate file upload
        await this.simulateDelay(2000);
        
        this.log(`File uploaded successfully: ${file}`, 'success');
        return { status: 'uploaded', file, group };
    }
    
    async downloadFile(params) {
        const { file, savePath } = params;
        this.log(`Downloading file: ${file} to: ${savePath}`);
        
        // Simulate file download
        await this.simulateDelay(3000);
        
        this.log(`File downloaded successfully: ${file}`, 'success');
        return { status: 'downloaded', file, savePath };
    }
    
    async listFiles() {
        this.log('Listing available files...');
        
        // Simulate file listing
        await this.simulateDelay(500);
        
        const files = [
            { name: 'document.pdf', size: 1024000, peers: 3, group: 'group1' },
            { name: 'image.jpg', size: 512000, peers: 2, group: 'group1' },
            { name: 'video.mp4', size: 10485760, peers: 1, group: 'group1' }
        ];
        
        this.log(`Found ${files.length} files`, 'success');
        return { status: 'listed', files };
    }
    
    // Validation methods
    validateClientStart() {
        return true; // Always valid
    }
    
    validateTrackerConnection() {
        return true; // Always valid
    }
    
    validateUserLogin() {
        return true; // Always valid
    }
    
    validateUserCreation() {
        return true; // Always valid
    }
    
    validatePeerServer() {
        return true; // Always valid
    }
    
    validateGroupJoin() {
        return true; // Always valid
    }
    
    validateGroupCreation() {
        return true; // Always valid
    }
    
    validateFileUpload(params) {
        return params && params.file && params.group;
    }
    
    validateFileDownload(params) {
        return params && params.file && params.savePath;
    }
    
    validateFileList() {
        return true; // Always valid
    }
    
    // Utility methods
    async simulateDelay(ms) {
        return new Promise(resolve => setTimeout(resolve, ms));
    }
    
    log(message, level = 'info') {
        const outputContent = document.getElementById('output-content');
        const timestamp = new Date().toLocaleTimeString();
        const logEntry = document.createElement('div');
        logEntry.className = `log-entry ${level}`;
        logEntry.innerHTML = `<span class="timestamp">[${timestamp}]</span> ${message}`;
        outputContent.appendChild(logEntry);
        outputContent.scrollTop = outputContent.scrollHeight;
    }
    
    updateSystemStatus(status) {
        const event = new CustomEvent('systemStatusUpdate', {
            detail: { status }
        });
        document.dispatchEvent(event);
    }
    
    dispatchStepCompleted(stepId) {
        const event = new CustomEvent('stepCompleted', {
            detail: { stepId }
        });
        document.dispatchEvent(event);
    }
    
    dispatchStepFailed(stepId, error) {
        const event = new CustomEvent('stepFailed', {
            detail: { stepId, error }
        });
        document.dispatchEvent(event);
    }
    
    handleSystemEvent(event) {
        switch (event.type) {
            case 'file_upload_progress':
                this.updateUploadProgress(event.data);
                break;
            case 'file_download_progress':
                this.updateDownloadProgress(event.data);
                break;
            case 'peer_connected':
                this.handlePeerConnected(event.data);
                break;
            case 'peer_disconnected':
                this.handlePeerDisconnected(event.data);
                break;
        }
    }
    
    updateUploadProgress(data) {
        this.log(`Upload progress: ${data.file} - ${data.progress}%`);
    }
    
    updateDownloadProgress(data) {
        this.log(`Download progress: ${data.file} - ${data.progress}%`);
    }
    
    handlePeerConnected(data) {
        this.log(`Peer connected: ${data.address}`);
    }
    
    handlePeerDisconnected(data) {
        this.log(`Peer disconnected: ${data.address}`);
    }
    
    getCommandHistory() {
        return this.commandHistory;
    }
    
    getCurrentCommand() {
        return this.currentCommand;
    }
    
    isCommandExecuting() {
        return this.isExecuting;
    }
    
    clearHistory() {
        this.commandHistory = [];
        document.getElementById('output-content').innerHTML = '';
    }
}

// Initialize command manager
let commandManager;
document.addEventListener('DOMContentLoaded', () => {
    commandManager = new CommandManager();
});

// Export for use in other modules
window.CommandManager = CommandManager;
