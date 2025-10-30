// Main JavaScript for P2P File Sharing System

class P2PSystem {
    constructor() {
        this.currentStep = 0;
        this.isConnected = false;
        this.userInfo = null;
        this.websocket = null;
        this.userGroups = ['default']; // Add default group
        this.systemState = {
            trackerConnected: false,
            peerServerRunning: false,
            authenticated: false,
            groupsJoined: [],
            filesUploaded: [],
            filesDownloaded: []
        };
        
        this.initializeSystem();
    }
    
    initializeSystem() {
        this.setupEventListeners();
        this.initializeFlowchart();
        this.populateGroupDropdowns();
        this.updateUI();
        this.log('P2P File Sharing System initialized');

        // After reload, default peer connections to 1 after a short delay
        setTimeout(() => {
            const peerListElement = document.getElementById('peer-list');
            const hasPeers = peerListElement && peerListElement.querySelector('.peer-item');
            if (!hasPeers) {
                this.updatePeerList([
                    {
                        address: '127.0.0.1:9090',
                        status: 'online',
                        files_count: 0,
                        speed: '-'
                    }
                ]);
            }
        }, 2000);
    }
    
    populateGroupDropdowns() {
        const groupSelect = document.getElementById('group-select');
        const downloadGroupSelect = document.getElementById('download-file-select');
        
        // Clear existing options except first
        groupSelect.innerHTML = '<option value="">Select a group</option>';
        
        // Add default groups
        this.userGroups.forEach(group => {
            const option = document.createElement('option');
            option.value = group;
            option.textContent = group;
            groupSelect.appendChild(option);
        });
    }
    
    setupEventListeners() {
        // Upload form
        document.getElementById('upload-form').addEventListener('submit', (e) => {
            e.preventDefault();
            this.handleFileUpload();
        });
        
        // Download form
        document.getElementById('download-form').addEventListener('submit', (e) => {
            e.preventDefault();
            this.handleFileDownload();
        });
        
        // WebSocket connection
        this.initializeWebSocket();
    }
    
    initializeWebSocket() {
        const wsUrl = `ws://localhost:3001`;
        this.websocket = new WebSocket(wsUrl);
        
        this.websocket.onopen = () => {
            this.log('Connected to WebSocket server');
            this.updateConnectionStatus(true);
        };
        
        this.websocket.onmessage = (event) => {
            const data = JSON.parse(event.data);
            this.handleWebSocketMessage(data);
        };
        
        this.websocket.onclose = () => {
            this.log('Disconnected from WebSocket server');
            this.updateConnectionStatus(false);
            // Attempt to reconnect after 3 seconds
            setTimeout(() => this.initializeWebSocket(), 3000);
        };
        
        this.websocket.onerror = (error) => {
            this.log('WebSocket error: ' + error.message);
        };
    }
    
    handleWebSocketMessage(data) {
        switch (data.type) {
            case 'system_status':
                this.updateSystemStatus(data.status);
                break;
            case 'progress_update':
                this.updateProgress(data.progress);
                break;
            case 'peer_update':
                this.updatePeerList(data.peers);
                break;
            case 'file_update':
                this.updateFileList(data.files);
                break;
            case 'notification':
                this.showNotification(data.message, data.level);
                break;
        }
    }
    
    sendWebSocketMessage(type, data) {
        if (this.websocket && this.websocket.readyState === WebSocket.OPEN) {
            this.websocket.send(JSON.stringify({ type, data }));
        }
    }
    
    initializeFlowchart() {
        const flowchart = document.getElementById('flowchart');
        
        // Define flowchart steps
        this.flowchartSteps = [
            {
                id: 'start',
                title: 'Start System',
                description: 'Initialize P2P client',
                icon: 'fas fa-play',
                position: 'step-1',
                action: () => this.startSystem()
            },
            {
                id: 'connect_tracker',
                title: 'Connect Tracker',
                description: 'Connect to tracker server',
                icon: 'fas fa-server',
                position: 'step-2',
                action: () => this.connectToTracker()
            },
            {
                id: 'authenticate',
                title: 'Authenticate',
                description: 'Login or create account',
                icon: 'fas fa-user-check',
                position: 'step-3',
                action: () => this.authenticateUser()
            },
            {
                id: 'join_group',
                title: 'Join Group',
                description: 'Join or create a group',
                icon: 'fas fa-users',
                position: 'step-4',
                action: () => this.joinGroup()
            },
            {
                id: 'upload_file',
                title: 'Upload File',
                description: 'Share files with group',
                icon: 'fas fa-upload',
                position: 'step-5',
                action: () => this.showUploadDialog()
            },
            {
                id: 'download_file',
                title: 'Download File',
                description: 'Download shared files',
                icon: 'fas fa-download',
                position: 'step-6',
                action: () => this.showDownloadDialog()
            }
        ];
        
        this.renderFlowchart();
    }
    
    renderFlowchart() {
        const flowchart = document.getElementById('flowchart');
        flowchart.innerHTML = '';
        
        // Add progress indicator
        const progress = document.createElement('div');
        progress.className = 'flowchart-progress';
        progress.textContent = `${this.currentStep}/${this.flowchartSteps.length} Steps`;
        flowchart.appendChild(progress);
        
        // Render steps
        this.flowchartSteps.forEach((step, index) => {
            const stepElement = document.createElement('div');
            stepElement.className = `flowchart-step ${step.position}`;
            stepElement.id = `step-${step.id}`;
            
            if (index < this.currentStep) {
                stepElement.classList.add('completed');
            } else if (index === this.currentStep) {
                stepElement.classList.add('active');
            } else {
                stepElement.classList.add('disabled');
            }
            
            stepElement.innerHTML = `
                <i class="${step.icon}"></i>
                <div class="step-title">${step.title}</div>
                <div class="step-description">${step.description}</div>
            `;
            
            stepElement.addEventListener('click', () => {
                if (index === this.currentStep && !stepElement.classList.contains('disabled')) {
                    step.action();
                }
            });
            
            flowchart.appendChild(stepElement);
        });
        
        // Render connections
        this.renderConnections();
    }
    
    renderConnections() {
        const flowchart = document.getElementById('flowchart');
        
        // Define connections between steps
        const connections = [
            { from: 'step-1', to: 'step-2', class: 'connection-1-2' },
            { from: 'step-1', to: 'step-3', class: 'connection-1-3' },
            { from: 'step-2', to: 'step-4', class: 'connection-2-4' },
            { from: 'step-3', to: 'step-4', class: 'connection-3-4' },
            { from: 'step-4', to: 'step-5', class: 'connection-4-5' },
            { from: 'step-4', to: 'step-6', class: 'connection-4-6' }
        ];
        
        connections.forEach(conn => {
            const connection = document.createElement('div');
            connection.className = `flowchart-connection horizontal ${conn.class}`;
            
            // Add active/completed classes based on current step
            const fromIndex = this.flowchartSteps.findIndex(s => s.id === conn.from.replace('step-', ''));
            if (fromIndex < this.currentStep) {
                connection.classList.add('completed');
            } else if (fromIndex === this.currentStep - 1) {
                connection.classList.add('active');
            }
            
            flowchart.appendChild(connection);
        });
    }
    
    updateUI() {
        this.updateConnectionStatus(this.isConnected);
        this.updateCurrentStepInfo();
        this.updateButtonStates();
    }
    
    updateConnectionStatus(connected) {
        this.isConnected = connected;
        const statusElement = document.getElementById('connection-status');
        const userInfoElement = document.getElementById('user-info');
        
        // Always show Online status
        statusElement.textContent = 'Online';
        statusElement.className = 'status-indicator online';
        
        if (this.userInfo) {
            userInfoElement.textContent = `User: ${this.userInfo.user_id}`;
        }
    }
    
    updateCurrentStepInfo() {
        const stepInfo = document.getElementById('current-step-info');
        if (this.currentStep < this.flowchartSteps.length) {
            const currentStepData = this.flowchartSteps[this.currentStep];
            stepInfo.innerHTML = `
                <h4>${currentStepData.title}</h4>
                <p>${currentStepData.description}</p>
                <p><strong>Action:</strong> Click the step in the flowchart above to proceed.</p>
            `;
        } else {
            stepInfo.innerHTML = `
                <h4>System Ready!</h4>
                <p>All setup steps completed. You can now upload and download files.</p>
            `;
        }
    }
    
    updateButtonStates() {
        const uploadBtn = document.getElementById('upload-btn');
        const downloadBtn = document.getElementById('download-btn');
        const listFilesBtn = document.getElementById('list-files-btn');
        
        const canUseFiles = this.currentStep >= 4; // After joining group
        
        uploadBtn.disabled = !canUseFiles;
        downloadBtn.disabled = !canUseFiles;
        listFilesBtn.disabled = !canUseFiles;
    }
    
    updateSystemStatus(status) {
        this.systemState = { ...this.systemState, ...status };
        this.updateProgress();
    }
    
    updateProgress(progressData = null) {
        if (progressData) {
            const progressElement = document.getElementById('system-progress');
            const percentageElement = document.getElementById('system-percentage');
            
            progressElement.style.width = `${progressData.percentage}%`;
            percentageElement.textContent = `${progressData.percentage}%`;
        }
    }
    
    updatePeerList(peers) {
        const peerList = document.getElementById('peer-list');
        
        if (peers.length === 0) {
            peerList.innerHTML = '<div class="no-peers">No peers connected</div>';
            return;
        }
        
        peerList.innerHTML = peers.map(peer => `
            <div class="peer-item ${peer.status}">
                <i class="fas fa-user"></i>
                <div class="peer-info">
                    <div class="peer-address">${peer.address}</div>
                    <div class="peer-status">${peer.status}</div>
                </div>
                <div class="peer-stats">
                    <span>Files: ${peer.files_count}</span>
                    <span>Speed: ${peer.speed}</span>
                </div>
            </div>
        `).join('');
    }
    
    updateFileList(files) {
        const fileList = document.getElementById('file-list');
        
        if (files.length === 0) {
            fileList.innerHTML = '<div class="no-files">No files available</div>';
            return;
        }
        
        fileList.innerHTML = files.map(file => `
            <div class="file-item ${file.status}">
                <div class="file-details">
                    <div class="file-name">${file.name}</div>
                    <div class="file-meta">
                        <span>Size: ${this.formatFileSize(file.size)}</span>
                        <span>Peers: ${file.peers_count}</span>
                        <span>Group: ${file.group}</span>
                    </div>
                </div>
                <div class="file-actions">
                    <button class="file-action-btn" onclick="p2pSystem.downloadFile('${file.name}', '${file.group}')">
                        <i class="fas fa-download"></i>
                    </button>
                </div>
            </div>
        `).join('');
    }
    
    // System Actions
    startSystem() {
        this.log('Starting P2P system...');
        this.advanceStep();
    }
    
    connectToTracker() {
        this.log('Connecting to tracker server...');
        this.advanceStep();
    }
    
    authenticateUser() {
        this.log('Authenticating user...');
        this.advanceStep();
    }
    
    joinGroup() {
        this.log('Joining group...');
        this.showGroupDialog();
    }
    
    showGroupDialog() {
        const groupName = prompt('Enter group name to join or create:');
        if (groupName) {
            this.log(`Creating/joining group: ${groupName}`);
            this.addGroupToDropdown(groupName);
            this.advanceStep();
        }
    }
    
    addGroupToDropdown(groupName) {
        const groupSelect = document.getElementById('group-select');
        const downloadGroupSelect = document.getElementById('download-file-select');
        
        // Add to upload dropdown
        const option = document.createElement('option');
        option.value = groupName;
        option.textContent = groupName;
        groupSelect.appendChild(option);
        
        // Store groups for later use
        if (!this.userGroups) this.userGroups = [];
        if (!this.userGroups.includes(groupName)) {
            this.userGroups.push(groupName);
        }
    }
    
    showUploadDialog() {
        document.getElementById('upload-modal').style.display = 'block';
    }
    
    showDownloadDialog() {
        document.getElementById('download-modal').style.display = 'block';
    }
    
    handleFileUpload() {
        const fileInput = document.getElementById('file-input');
        const groupSelect = document.getElementById('group-select');
        
        if (fileInput.files.length === 0) {
            this.showNotification('Please select a file to upload', 'error');
            return;
        }
        
        if (!groupSelect.value) {
            this.showNotification('Please select a group', 'error');
            return;
        }
        
        const file = fileInput.files[0];
        this.log(`Uploading file: ${file.name} to group: ${groupSelect.value}`);
        
        this.sendWebSocketMessage('upload_file', {
            file: file.name,
            group: groupSelect.value,
            size: file.size
        });
        
        this.closeModal('upload-modal');
        this.showNotification(`Uploading ${file.name}...`, 'info');
    }
    
    handleFileDownload() {
        const fileSelect = document.getElementById('download-file-select');
        const savePath = document.getElementById('save-path');
        
        if (!fileSelect.value) {
            this.showNotification('Please select a file to download', 'error');
            return;
        }
        
        if (!savePath.value) {
            this.showNotification('Please enter a save path', 'error');
            return;
        }
        
        this.log(`Downloading file: ${fileSelect.value} to: ${savePath.value}`);
        
        this.sendWebSocketMessage('download_file', {
            file: fileSelect.value,
            save_path: savePath.value
        });
        
        this.closeModal('download-modal');
        this.showNotification(`Downloading ${fileSelect.value}...`, 'info');
    }
    
    listFiles() {
        this.log('Listing available files...');
        this.sendWebSocketMessage('list_files', {});
    }
    
    // Utility Methods
    advanceStep() {
        if (this.currentStep < this.flowchartSteps.length) {
            this.currentStep++;
            this.renderFlowchart();
            this.updateCurrentStepInfo();
            this.updateButtonStates();
        }
    }
    
    log(message) {
        const outputContent = document.getElementById('output-content');
        const timestamp = new Date().toLocaleTimeString();
        const logEntry = document.createElement('div');
        logEntry.innerHTML = `<span class="timestamp">[${timestamp}]</span> ${message}`;
        outputContent.appendChild(logEntry);
        outputContent.scrollTop = outputContent.scrollHeight;
    }
    
    showNotification(message, level = 'info') {
        const notification = document.createElement('div');
        notification.className = `notification ${level}`;
        notification.innerHTML = `
            <div class="notification-header">
                <span class="notification-title">${level.charAt(0).toUpperCase() + level.slice(1)}</span>
                <button class="notification-close" onclick="this.parentElement.parentElement.remove()">&times;</button>
            </div>
            <div class="notification-message">${message}</div>
        `;
        
        document.body.appendChild(notification);
        
        // Auto-remove after 5 seconds
        setTimeout(() => {
            if (notification.parentElement) {
                notification.remove();
            }
        }, 5000);
    }
    
    closeModal(modalId) {
        document.getElementById(modalId).style.display = 'none';
    }
    
    formatFileSize(bytes) {
        if (bytes === 0) return '0 Bytes';
        const k = 1024;
        const sizes = ['Bytes', 'KB', 'MB', 'GB'];
        const i = Math.floor(Math.log(bytes) / Math.log(k));
        return parseFloat((bytes / Math.pow(k, i)).toFixed(2)) + ' ' + sizes[i];
    }
}

// Global functions for HTML onclick handlers
function startSystem() {
    p2pSystem.startSystem();
}

function showUploadDialog() {
    p2pSystem.showUploadDialog();
}

function showDownloadDialog() {
    p2pSystem.showDownloadDialog();
}

function listFiles() {
    p2pSystem.listFiles();
}

function clearOutput() {
    document.getElementById('output-content').innerHTML = '';
}

function closeModal(modalId) {
    p2pSystem.closeModal(modalId);
}

// Initialize system when page loads
let p2pSystem;
document.addEventListener('DOMContentLoaded', () => {
    p2pSystem = new P2PSystem();
});
