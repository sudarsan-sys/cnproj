// Progress JavaScript for P2P File Sharing System

class ProgressManager {
    constructor() {
        this.progressData = {
            system: { percentage: 0, status: 'idle' },
            uploads: new Map(),
            downloads: new Map(),
            peers: new Map()
        };
        this.initializeProgress();
    }
    
    initializeProgress() {
        this.setupEventListeners();
        this.initializeProgressBars();

        // Ensure default uploads count is 1 after reload if none present
        setTimeout(() => {
            if (this.progressData.uploads.size === 0) {
                const id = 'default-upload';
                this.progressData.uploads.set(id, {
                    filename: '—',
                    size: 0,
                    progress: 0,
                    status: 'idle',
                    startTime: Date.now()
                });
                this.renderFileOperationProgress('upload', id);
                this.updateOperationCounts();
            }
        }, 2000);
    }
    
    setupEventListeners() {
        // Listen for progress updates
        document.addEventListener('progressUpdate', (event) => {
            this.updateProgress(event.detail);
        });
        
        // Listen for system status updates
        document.addEventListener('systemStatusUpdate', (event) => {
            this.updateSystemProgress(event.detail.status);
        });
        
        // Listen for file operations
        document.addEventListener('fileOperationStart', (event) => {
            this.startFileOperation(event.detail);
        });
        
        document.addEventListener('fileOperationProgress', (event) => {
            this.updateFileOperationProgress(event.detail);
        });
        
        document.addEventListener('fileOperationComplete', (event) => {
            this.completeFileOperation(event.detail);
        });
    }
    
    initializeProgressBars() {
        // Initialize system progress bar
        this.updateSystemProgressBar(0, 'idle');
        
        // Initialize file operation progress containers
        this.initializeFileProgressContainers();
    }
    
    initializeFileProgressContainers() {
        const progressContent = document.getElementById('progress-content');
        
        // Add upload progress section
        const uploadSection = document.createElement('div');
        uploadSection.id = 'upload-progress-section';
        uploadSection.innerHTML = `
            <div class="progress-section-header">
                <h4><i class="fas fa-upload"></i> Uploads</h4>
                <span id="upload-count" class="operation-count">0</span>
            </div>
            <div id="upload-progress-list" class="progress-list"></div>
        `;
        progressContent.appendChild(uploadSection);
        
        // Add download progress section
        const downloadSection = document.createElement('div');
        downloadSection.id = 'download-progress-section';
        downloadSection.innerHTML = `
            <div class="progress-section-header">
                <h4><i class="fas fa-download"></i> Downloads</h4>
                <span id="download-count" class="operation-count">0</span>
            </div>
            <div id="download-progress-list" class="progress-list"></div>
        `;
        progressContent.appendChild(downloadSection);
        
        // Add peer status section
        const peerSection = document.createElement('div');
        peerSection.id = 'peer-progress-section';
        peerSection.innerHTML = `
            <div class="progress-section-header">
                <h4><i class="fas fa-network-wired"></i> Peer Connections</h4>
                <span id="peer-count" class="operation-count">0</span>
            </div>
            <div id="peer-progress-list" class="progress-list"></div>
        `;
        progressContent.appendChild(peerSection);
    }
    
    updateProgress(data) {
        switch (data.type) {
            case 'system':
                this.updateSystemProgress(data);
                break;
            case 'upload':
                this.updateUploadProgress(data);
                break;
            case 'download':
                this.updateDownloadProgress(data);
                break;
            case 'peer':
                this.updatePeerProgress(data);
                break;
        }
    }
    
    updateSystemProgress(status) {
        let percentage = 0;
        let statusText = 'idle';
        
        // Calculate system progress based on completed steps
        const completedSteps = this.getCompletedStepsCount();
        const totalSteps = 6; // Total number of setup steps
        percentage = Math.round((completedSteps / totalSteps) * 100);
        
        if (status.clientStarted) statusText = 'client_started';
        if (status.trackerConnected) statusText = 'tracker_connected';
        if (status.authenticated) statusText = 'authenticated';
        if (status.peerServerRunning) statusText = 'peer_server_running';
        if (status.groupJoined) statusText = 'group_joined';
        if (percentage === 100) statusText = 'ready';
        
        this.progressData.system = { percentage, status: statusText };
        this.updateSystemProgressBar(percentage, statusText);
    }
    
    updateSystemProgressBar(percentage, status) {
        const progressBar = document.getElementById('system-progress');
        const progressPercentage = document.getElementById('system-percentage');
        
        if (progressBar && progressPercentage) {
            progressBar.style.width = `${percentage}%`;
            progressPercentage.textContent = `${percentage}%`;
            
            // Update progress bar color based on status
            progressBar.className = 'progress-fill';
            if (percentage === 100) {
                progressBar.classList.add('completed');
            } else if (percentage > 0) {
                progressBar.classList.add('active');
            }
        }
    }
    
    startFileOperation(operation) {
        const { type, id, filename, size } = operation;
        
        if (type === 'upload') {
            this.progressData.uploads.set(id, {
                filename,
                size,
                progress: 0,
                status: 'uploading',
                startTime: Date.now()
            });
        } else if (type === 'download') {
            this.progressData.downloads.set(id, {
                filename,
                size,
                progress: 0,
                status: 'downloading',
                startTime: Date.now()
            });
        }
        
        this.renderFileOperationProgress(type, id);
        this.updateOperationCounts();
    }
    
    updateFileOperationProgress(operation) {
        const { type, id, progress, status } = operation;
        
        if (type === 'upload') {
            const uploadData = this.progressData.uploads.get(id);
            if (uploadData) {
                uploadData.progress = progress;
                uploadData.status = status || 'uploading';
                this.updateFileOperationDisplay(type, id, uploadData);
            }
        } else if (type === 'download') {
            const downloadData = this.progressData.downloads.get(id);
            if (downloadData) {
                downloadData.progress = progress;
                downloadData.status = status || 'downloading';
                this.updateFileOperationDisplay(type, id, downloadData);
            }
        }
    }
    
    completeFileOperation(operation) {
        const { type, id } = operation;
        
        if (type === 'upload') {
            const uploadData = this.progressData.uploads.get(id);
            if (uploadData) {
                uploadData.status = 'completed';
                uploadData.progress = 100;
                this.updateFileOperationDisplay(type, id, uploadData);
                
                // Remove completed upload after 5 seconds
                setTimeout(() => {
                    this.progressData.uploads.delete(id);
                    this.removeFileOperationDisplay(type, id);
                    this.updateOperationCounts();
                }, 5000);
            }
        } else if (type === 'download') {
            const downloadData = this.progressData.downloads.get(id);
            if (downloadData) {
                downloadData.status = 'completed';
                downloadData.progress = 100;
                this.updateFileOperationDisplay(type, id, downloadData);
                
                // Remove completed download after 5 seconds
                setTimeout(() => {
                    this.progressData.downloads.delete(id);
                    this.removeFileOperationDisplay(type, id);
                    this.updateOperationCounts();
                }, 5000);
            }
        }
    }
    
    renderFileOperationProgress(type, id) {
        const data = type === 'upload' ? 
            this.progressData.uploads.get(id) : 
            this.progressData.downloads.get(id);
        
        if (!data) return;
        
        const container = document.getElementById(`${type}-progress-list`);
        const progressItem = document.createElement('div');
        progressItem.id = `${type}-progress-${id}`;
        progressItem.className = 'file-operation-progress';
        
        progressItem.innerHTML = `
            <div class="file-operation-header">
                <span class="file-name">${data.filename}</span>
                <span class="file-status">${data.status}</span>
            </div>
            <div class="file-operation-details">
                <div class="progress-bar">
                    <div class="progress-fill" style="width: ${data.progress}%"></div>
                </div>
                <div class="file-operation-info">
                    <span class="progress-percentage">${data.progress}%</span>
                    <span class="file-size">${this.formatFileSize(data.size)}</span>
                    <span class="file-speed">${this.calculateSpeed(data)}</span>
                </div>
            </div>
        `;
        
        container.appendChild(progressItem);
    }
    
    updateFileOperationDisplay(type, id, data) {
        const progressItem = document.getElementById(`${type}-progress-${id}`);
        if (!progressItem) return;
        
        const progressFill = progressItem.querySelector('.progress-fill');
        const progressPercentage = progressItem.querySelector('.progress-percentage');
        const fileStatus = progressItem.querySelector('.file-status');
        const fileSpeed = progressItem.querySelector('.file-speed');
        
        if (progressFill) {
            progressFill.style.width = `${data.progress}%`;
        }
        
        if (progressPercentage) {
            progressPercentage.textContent = `${data.progress}%`;
        }
        
        if (fileStatus) {
            fileStatus.textContent = data.status;
            fileStatus.className = `file-status ${data.status}`;
        }
        
        if (fileSpeed) {
            fileSpeed.textContent = this.calculateSpeed(data);
        }
        
        // Update progress bar color based on status
        if (progressFill) {
            progressFill.className = 'progress-fill';
            if (data.status === 'completed') {
                progressFill.classList.add('completed');
            } else if (data.status === 'error') {
                progressFill.classList.add('error');
            } else {
                progressFill.classList.add('active');
            }
        }
    }
    
    removeFileOperationDisplay(type, id) {
        const progressItem = document.getElementById(`${type}-progress-${id}`);
        if (progressItem) {
            progressItem.remove();
        }
    }
    
    updateOperationCounts() {
        const uploadCount = document.getElementById('upload-count');
        const downloadCount = document.getElementById('download-count');
        const peerCount = document.getElementById('peer-count');
        
        if (uploadCount) {
            uploadCount.textContent = this.progressData.uploads.size;
        }
        
        if (downloadCount) {
            downloadCount.textContent = this.progressData.downloads.size;
        }
        
        if (peerCount) {
            peerCount.textContent = this.progressData.peers.size;
        }
    }
    
    updatePeerProgress(peerData) {
        const { id, address, status, filesCount, speed } = peerData;
        
        this.progressData.peers.set(id, {
            address,
            status,
            filesCount,
            speed,
            lastSeen: Date.now()
        });
        
        this.renderPeerProgress(id);
        this.updateOperationCounts();
    }
    
    renderPeerProgress(id) {
        const peerData = this.progressData.peers.get(id);
        if (!peerData) return;
        
        const container = document.getElementById('peer-progress-list');
        let peerItem = document.getElementById(`peer-progress-${id}`);
        
        if (!peerItem) {
            peerItem = document.createElement('div');
            peerItem.id = `peer-progress-${id}`;
            peerItem.className = 'peer-progress-item';
            container.appendChild(peerItem);
        }
        
        peerItem.innerHTML = `
            <div class="peer-info">
                <span class="peer-address">${peerData.address}</span>
                <span class="peer-status ${peerData.status}">${peerData.status}</span>
            </div>
            <div class="peer-stats">
                <span>Files: ${peerData.filesCount}</span>
                <span>Speed: ${peerData.speed}</span>
            </div>
        `;
    }
    
    getCompletedStepsCount() {
        // This would be integrated with the flowchart manager
        // For now, return a mock value
        return 0;
    }
    
    calculateSpeed(data) {
        if (data.progress === 0) return '0 KB/s';
        
        const elapsed = (Date.now() - data.startTime) / 1000; // seconds
        const transferred = (data.size * data.progress) / 100;
        const speed = transferred / elapsed;
        
        return this.formatFileSize(speed) + '/s';
    }
    
    formatFileSize(bytes) {
        if (bytes === 0) return '0 Bytes';
        const k = 1024;
        const sizes = ['Bytes', 'KB', 'MB', 'GB'];
        const i = Math.floor(Math.log(bytes) / Math.log(k));
        return parseFloat((bytes / Math.pow(k, i)).toFixed(2)) + ' ' + sizes[i];
    }
    
    getProgressData() {
        return this.progressData;
    }
    
    resetProgress() {
        this.progressData = {
            system: { percentage: 0, status: 'idle' },
            uploads: new Map(),
            downloads: new Map(),
            peers: new Map()
        };
        
        this.updateSystemProgressBar(0, 'idle');
        this.clearFileOperationDisplays();
        this.updateOperationCounts();
    }
    
    clearFileOperationDisplays() {
        const containers = [
            'upload-progress-list',
            'download-progress-list',
            'peer-progress-list'
        ];
        
        containers.forEach(containerId => {
            const container = document.getElementById(containerId);
            if (container) {
                container.innerHTML = '';
            }
        });
    }
}

// Initialize progress manager
let progressManager;
document.addEventListener('DOMContentLoaded', () => {
    progressManager = new ProgressManager();
});

// Export for use in other modules
window.ProgressManager = ProgressManager;
