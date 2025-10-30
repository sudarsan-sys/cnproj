// WebSocket JavaScript for P2P File Sharing System

class WebSocketManager {
    constructor() {
        this.websocket = null;
        this.reconnectAttempts = 0;
        this.maxReconnectAttempts = 5;
        this.reconnectDelay = 3000;
        this.isConnected = false;
        this.messageQueue = [];
        this.eventHandlers = new Map();
        this.initializeWebSocket();
    }
    
    initializeWebSocket() {
        this.connect();
        this.setupEventHandlers();
    }
    
    connect() {
        try {
            const wsUrl = this.getWebSocketUrl();
            this.websocket = new WebSocket(wsUrl);
            
            this.websocket.onopen = (event) => {
                this.handleConnectionOpen(event);
            };
            
            this.websocket.onmessage = (event) => {
                this.handleMessage(event);
            };
            
            this.websocket.onclose = (event) => {
                this.handleConnectionClose(event);
            };
            
            this.websocket.onerror = (error) => {
                this.handleError(error);
            };
            
        } catch (error) {
            console.error('Failed to create WebSocket connection:', error);
            this.scheduleReconnect();
        }
    }
    
    getWebSocketUrl() {
        const protocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:';
        const host = window.location.hostname;
        const port = '3001'; // WebSocket server port
        return `${protocol}//${host}:${port}`;
    }
    
    handleConnectionOpen(event) {
        console.log('WebSocket connection established');
        this.isConnected = true;
        this.reconnectAttempts = 0;
        
        // Process queued messages
        this.processMessageQueue();
        
        // Notify connection established
        this.dispatchEvent('connectionEstablished', { event });
        
        // Send initial handshake
        this.sendMessage('handshake', {
            clientType: 'web',
            version: '1.0.0',
            timestamp: Date.now()
        });
    }
    
    handleMessage(event) {
        try {
            const data = JSON.parse(event.data);
            this.processMessage(data);
        } catch (error) {
            console.error('Failed to parse WebSocket message:', error);
        }
    }
    
    processMessage(data) {
        const { type, payload, timestamp } = data;
        
        // Log message for debugging
        console.log('Received WebSocket message:', type, payload);
        
        // Dispatch event to registered handlers
        this.dispatchEvent(type, payload);
        
        // Handle specific message types
        switch (type) {
            case 'system_status':
                this.handleSystemStatus(payload);
                break;
            case 'progress_update':
                this.handleProgressUpdate(payload);
                break;
            case 'peer_update':
                this.handlePeerUpdate(payload);
                break;
            case 'file_update':
                this.handleFileUpdate(payload);
                break;
            case 'notification':
                this.handleNotification(payload);
                break;
            case 'error':
                this.handleError(payload);
                break;
        }
    }
    
    handleConnectionClose(event) {
        console.log('WebSocket connection closed:', event.code, event.reason);
        this.isConnected = false;
        
        // Notify connection lost
        this.dispatchEvent('connectionLost', { event });
        
        // Attempt to reconnect if not a normal closure
        if (event.code !== 1000 && this.reconnectAttempts < this.maxReconnectAttempts) {
            this.scheduleReconnect();
        }
    }
    
    handleError(error) {
        console.error('WebSocket error:', error);
        this.dispatchEvent('connectionError', { error });
    }
    
    scheduleReconnect() {
        if (this.reconnectAttempts >= this.maxReconnectAttempts) {
            console.error('Max reconnection attempts reached');
            this.dispatchEvent('connectionFailed', { 
                message: 'Unable to establish connection after multiple attempts' 
            });
            return;
        }
        
        this.reconnectAttempts++;
        const delay = this.reconnectDelay * Math.pow(2, this.reconnectAttempts - 1);
        
        console.log(`Attempting to reconnect in ${delay}ms (attempt ${this.reconnectAttempts})`);
        
        setTimeout(() => {
            this.connect();
        }, delay);
    }
    
    processMessageQueue() {
        while (this.messageQueue.length > 0 && this.isConnected) {
            const message = this.messageQueue.shift();
            this.sendRawMessage(message);
        }
    }
    
    sendMessage(type, payload) {
        const message = {
            type,
            payload,
            timestamp: Date.now()
        };
        
        if (this.isConnected) {
            this.sendRawMessage(message);
        } else {
            // Queue message for later sending
            this.messageQueue.push(message);
        }
    }
    
    sendRawMessage(message) {
        if (this.websocket && this.websocket.readyState === WebSocket.OPEN) {
            try {
                this.websocket.send(JSON.stringify(message));
            } catch (error) {
                console.error('Failed to send WebSocket message:', error);
            }
        }
    }
    
    // Message handlers
    handleSystemStatus(payload) {
        const event = new CustomEvent('systemStatusUpdate', {
            detail: { status: payload }
        });
        document.dispatchEvent(event);
    }
    
    handleProgressUpdate(payload) {
        const event = new CustomEvent('progressUpdate', {
            detail: payload
        });
        document.dispatchEvent(event);
    }
    
    handlePeerUpdate(payload) {
        const event = new CustomEvent('peerUpdate', {
            detail: payload
        });
        document.dispatchEvent(event);
    }
    
    handleFileUpdate(payload) {
        const event = new CustomEvent('fileUpdate', {
            detail: payload
        });
        document.dispatchEvent(event);
    }
    
    handleNotification(payload) {
        const { message, level, duration } = payload;
        this.showNotification(message, level, duration);
    }
    
    showNotification(message, level = 'info', duration = 5000) {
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
        
        // Auto-remove after specified duration
        setTimeout(() => {
            if (notification.parentElement) {
                notification.remove();
            }
        }, duration);
    }
    
    // Event system
    addEventListener(eventType, handler) {
        if (!this.eventHandlers.has(eventType)) {
            this.eventHandlers.set(eventType, []);
        }
        this.eventHandlers.get(eventType).push(handler);
    }
    
    removeEventListener(eventType, handler) {
        if (this.eventHandlers.has(eventType)) {
            const handlers = this.eventHandlers.get(eventType);
            const index = handlers.indexOf(handler);
            if (index > -1) {
                handlers.splice(index, 1);
            }
        }
    }
    
    dispatchEvent(eventType, data) {
        if (this.eventHandlers.has(eventType)) {
            this.eventHandlers.get(eventType).forEach(handler => {
                try {
                    handler(data);
                } catch (error) {
                    console.error(`Error in event handler for ${eventType}:`, error);
                }
            });
        }
    }
    
    setupEventHandlers() {
        // Handle system commands
        this.addEventListener('startSystem', (data) => {
            this.sendMessage('start_system', data);
        });
        
        this.addEventListener('connectTracker', (data) => {
            this.sendMessage('connect_tracker', data);
        });
        
        this.addEventListener('authenticate', (data) => {
            this.sendMessage('authenticate', data);
        });
        
        this.addEventListener('joinGroup', (data) => {
            this.sendMessage('join_group', data);
        });
        
        this.addEventListener('uploadFile', (data) => {
            this.sendMessage('upload_file', data);
        });
        
        this.addEventListener('downloadFile', (data) => {
            this.sendMessage('download_file', data);
        });
        
        this.addEventListener('listFiles', (data) => {
            this.sendMessage('list_files', data);
        });
    }
    
    // Public API methods
    startSystem() {
        this.sendMessage('start_system', {});
    }
    
    connectToTracker(host = 'localhost', port = 8080) {
        this.sendMessage('connect_tracker', { host, port });
    }
    
    authenticateUser(userId, password) {
        this.sendMessage('authenticate', { userId, password });
    }
    
    joinGroup(groupId) {
        this.sendMessage('join_group', { groupId });
    }
    
    createGroup(groupId) {
        this.sendMessage('create_group', { groupId });
    }
    
    uploadFile(file, groupId) {
        this.sendMessage('upload_file', { file, groupId });
    }
    
    downloadFile(filename, groupId, savePath) {
        this.sendMessage('download_file', { filename, groupId, savePath });
    }
    
    listFiles(groupId = '') {
        this.sendMessage('list_files', { groupId });
    }
    
    getConnectionStatus() {
        return {
            connected: this.isConnected,
            reconnectAttempts: this.reconnectAttempts,
            queuedMessages: this.messageQueue.length
        };
    }
    
    disconnect() {
        if (this.websocket) {
            this.websocket.close(1000, 'Client disconnect');
        }
    }
    
    reconnect() {
        this.disconnect();
        this.reconnectAttempts = 0;
        setTimeout(() => this.connect(), 1000);
    }
}

// Initialize WebSocket manager
let websocketManager;
document.addEventListener('DOMContentLoaded', () => {
    websocketManager = new WebSocketManager();
});

// Export for use in other modules
window.WebSocketManager = WebSocketManager;
