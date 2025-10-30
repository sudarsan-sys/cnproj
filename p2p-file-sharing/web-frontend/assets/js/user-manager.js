// User Manager JavaScript for P2P File Sharing System

class UserManager {
    constructor() {
        this.users = new Map();
        this.currentUser = null;
        this.userSessions = new Map();
        this.initializeUserManager();
    }
    
    initializeUserManager() {
        this.loadUsersFromStorage();
        this.setupEventListeners();
        this.createDefaultUser();
        this.updateUserInterface();
    }
    
    setupEventListeners() {
        // Listen for user management events
        document.addEventListener('userLogin', (event) => {
            this.loginUser(event.detail);
        });
        
        document.addEventListener('userLogout', (event) => {
            this.logoutUser(event.detail.userId);
        });
        
        document.addEventListener('userCreate', (event) => {
            this.createUser(event.detail);
        });
        
        document.addEventListener('userSwitch', (event) => {
            this.switchUser(event.detail.userId);
        });
    }
    
    createDefaultUser() {
        if (this.users.size === 0) {
            this.createUser({
                username: 'default_user',
                password: 'password123',
                email: 'user@example.com',
                displayName: 'Default User'
            });
        }
    }
    
    createUser(userData) {
        const userId = this.generateUserId();
        const user = {
            id: userId,
            username: userData.username,
            password: userData.password,
            email: userData.email,
            displayName: userData.displayName || userData.username,
            createdAt: new Date().toISOString(),
            lastLogin: null,
            groups: ['default'],
            files: [],
            settings: {
                theme: 'light',
                notifications: true,
                autoConnect: true
            }
        };
        
        this.users.set(userId, user);
        this.saveUsersToStorage();
        
        // Auto-login if no current user
        if (!this.currentUser) {
            this.loginUser({ userId, password: userData.password });
        }
        
        this.updateUserInterface();
        this.showNotification(`User ${user.displayName} created successfully`, 'success');
        
        return userId;
    }
    
    loginUser(loginData) {
        let user = null;
        
        // Find user by username or userId
        if (loginData.userId) {
            user = this.users.get(loginData.userId);
        } else if (loginData.username) {
            for (let [id, u] of this.users) {
                if (u.username === loginData.username) {
                    user = u;
                    break;
                }
            }
        }
        
        if (!user) {
            this.showNotification('User not found', 'error');
            return false;
        }
        
        if (user.password !== loginData.password) {
            this.showNotification('Invalid password', 'error');
            return false;
        }
        
        // Create session
        const sessionId = this.generateSessionId();
        const session = {
            userId: user.id,
            loginTime: new Date().toISOString(),
            lastActivity: new Date().toISOString(),
            isActive: true
        };
        
        this.userSessions.set(sessionId, session);
        this.currentUser = user;
        user.lastLogin = new Date().toISOString();
        
        this.saveUsersToStorage();
        this.updateUserInterface();
        
        // Dispatch login event
        const event = new CustomEvent('userLoggedIn', {
            detail: { user, sessionId }
        });
        document.dispatchEvent(event);
        
        this.showNotification(`Welcome back, ${user.displayName}!`, 'success');
        return true;
    }
    
    logoutUser(userId) {
        if (this.currentUser && this.currentUser.id === userId) {
            // Clear current session
            for (let [sessionId, session] of this.userSessions) {
                if (session.userId === userId) {
                    session.isActive = false;
                    break;
                }
            }
            
            this.currentUser = null;
            this.updateUserInterface();
            
            this.showNotification('Logged out successfully', 'info');
        }
    }
    
    switchUser(userId) {
        const user = this.users.get(userId);
        if (!user) {
            this.showNotification('User not found', 'error');
            return false;
        }
        
        // Logout current user if any
        if (this.currentUser) {
            this.logoutUser(this.currentUser.id);
        }
        
        // Login new user
        this.loginUser({ userId, password: user.password });
        return true;
    }
    
    deleteUser(userId) {
        if (this.users.size <= 1) {
            this.showNotification('Cannot delete the last user', 'error');
            return false;
        }
        
        const user = this.users.get(userId);
        if (!user) {
            this.showNotification('User not found', 'error');
            return false;
        }
        
        // If deleting current user, switch to another user
        if (this.currentUser && this.currentUser.id === userId) {
            const otherUsers = Array.from(this.users.keys()).filter(id => id !== userId);
            if (otherUsers.length > 0) {
                this.switchUser(otherUsers[0]);
            }
        }
        
        this.users.delete(userId);
        this.saveUsersToStorage();
        this.updateUserInterface();
        
        this.showNotification(`User ${user.displayName} deleted`, 'info');
        return true;
    }
    
    updateUserInterface() {
        this.updateUserDropdown();
        this.updateUserInfo();
        this.updateUserList();
    }
    
    updateUserDropdown() {
        const userSelect = document.getElementById('user-select');
        if (!userSelect) return;
        
        userSelect.innerHTML = '<option value="">Select User</option>';
        
        this.users.forEach((user, userId) => {
            const option = document.createElement('option');
            option.value = userId;
            option.textContent = `${user.displayName} (${user.username})`;
            if (this.currentUser && this.currentUser.id === userId) {
                option.selected = true;
            }
            userSelect.appendChild(option);
        });
    }
    
    updateUserInfo() {
        const userInfoElement = document.getElementById('user-info');
        if (!userInfoElement) return;
        
        if (this.currentUser) {
            userInfoElement.innerHTML = `
                <div class="user-info-content">
                    <span class="user-name">${this.currentUser.displayName}</span>
                    <span class="user-status online">Online</span>
                </div>
            `;
        } else {
            userInfoElement.innerHTML = '<span class="user-status offline">No User</span>';
        }
    }
    
    updateUserList() {
        const userListElement = document.getElementById('user-list');
        if (!userListElement) return;
        
        userListElement.innerHTML = '';
        
        this.users.forEach((user, userId) => {
            const userItem = document.createElement('div');
            userItem.className = `user-item ${this.currentUser && this.currentUser.id === userId ? 'active' : ''}`;
            userItem.innerHTML = `
                <div class="user-avatar">
                    <i class="fas fa-user"></i>
                </div>
                <div class="user-details">
                    <div class="user-name">${user.displayName}</div>
                    <div class="user-username">@${user.username}</div>
                    <div class="user-stats">
                        <span>Groups: ${user.groups.length}</span>
                        <span>Files: ${user.files.length}</span>
                    </div>
                </div>
                <div class="user-actions">
                    ${this.currentUser && this.currentUser.id === userId ? 
                        '<button class="btn btn-small btn-secondary" onclick="userManager.logoutUser(\'' + userId + '\')">Logout</button>' :
                        '<button class="btn btn-small btn-primary" onclick="userManager.switchUser(\'' + userId + '\')">Switch</button>'
                    }
                    <button class="btn btn-small btn-danger" onclick="userManager.deleteUser(\'' + userId + '\')">Delete</button>
                </div>
            `;
            userListElement.appendChild(userItem);
        });
    }
    
    showUserManagementDialog() {
        const modal = document.getElementById('user-management-modal');
        if (modal) {
            modal.style.display = 'block';
            this.updateUserList();
        }
    }
    
    showCreateUserDialog() {
        const modal = document.getElementById('create-user-modal');
        if (modal) {
            modal.style.display = 'block';
        }
    }
    
    handleCreateUserForm(event) {
        event.preventDefault();
        
        const formData = new FormData(event.target);
        const userData = {
            username: formData.get('username'),
            password: formData.get('password'),
            email: formData.get('email'),
            displayName: formData.get('displayName')
        };
        
        // Validate input
        if (!userData.username || !userData.password) {
            this.showNotification('Username and password are required', 'error');
            return;
        }
        
        // Check if username already exists
        for (let [id, user] of this.users) {
            if (user.username === userData.username) {
                this.showNotification('Username already exists', 'error');
                return;
            }
        }
        
        this.createUser(userData);
        this.closeModal('create-user-modal');
        event.target.reset();
    }
    
    closeModal(modalId) {
        const modal = document.getElementById(modalId);
        if (modal) {
            modal.style.display = 'none';
        }
    }
    
    generateUserId() {
        return 'user_' + Date.now() + '_' + Math.random().toString(36).substr(2, 9);
    }
    
    generateSessionId() {
        return 'session_' + Date.now() + '_' + Math.random().toString(36).substr(2, 9);
    }
    
    saveUsersToStorage() {
        try {
            const usersData = Array.from(this.users.entries());
            localStorage.setItem('p2p_users', JSON.stringify(usersData));
        } catch (error) {
            console.error('Failed to save users to storage:', error);
        }
    }
    
    loadUsersFromStorage() {
        try {
            const usersData = localStorage.getItem('p2p_users');
            if (usersData) {
                const users = JSON.parse(usersData);
                this.users = new Map(users);
            }
        } catch (error) {
            console.error('Failed to load users from storage:', error);
        }
    }
    
    getCurrentUser() {
        return this.currentUser;
    }
    
    getAllUsers() {
        return Array.from(this.users.values());
    }
    
    getUserById(userId) {
        return this.users.get(userId);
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
}

// Initialize user manager
let userManager;
document.addEventListener('DOMContentLoaded', () => {
    userManager = new UserManager();
});

// Export for use in other modules
window.UserManager = UserManager;
