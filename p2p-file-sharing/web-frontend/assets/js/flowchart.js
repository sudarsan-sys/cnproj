// Flowchart JavaScript for P2P File Sharing System

class FlowchartManager {
    constructor() {
        this.steps = [];
        this.currentStep = 0;
        this.animations = new Map();
        this.initializeFlowchart();
    }
    
    initializeFlowchart() {
        this.defineSteps();
        this.setupEventListeners();
        this.renderFlowchart();
    }
    
    defineSteps() {
        this.steps = [
            {
                id: 'start',
                title: 'Start System',
                description: 'Initialize P2P client and connect to tracker',
                icon: 'fas fa-play',
                position: {},
                prerequisites: [],
                actions: ['start_client', 'connect_tracker'],
                status: 'pending'
            },
            {
                id: 'authenticate',
                title: 'Authenticate',
                description: 'Login or create user account',
                icon: 'fas fa-user-check',
                position: {},
                prerequisites: ['start'],
                actions: ['login_user', 'create_user'],
                status: 'pending'
            },
            {
                id: 'setup_peer',
                title: 'Setup Peer Server',
                description: 'Start local peer server for file sharing',
                icon: 'fas fa-server',
                position: {},
                prerequisites: ['start'],
                actions: ['start_peer_server'],
                status: 'pending'
            },
            {
                id: 'join_group',
                title: 'Join Group',
                description: 'Join or create a sharing group',
                icon: 'fas fa-users',
                position: {},
                prerequisites: ['authenticate', 'setup_peer'],
                actions: ['join_group', 'create_group'],
                status: 'pending'
            },
            {
                id: 'upload_file',
                title: 'Upload File',
                description: 'Share files with group members',
                icon: 'fas fa-upload',
                position: {},
                prerequisites: ['join_group'],
                actions: ['upload_file'],
                status: 'pending'
            },
            {
                id: 'download_file',
                title: 'Download File',
                description: 'Download files from other peers',
                icon: 'fas fa-download',
                position: {},
                prerequisites: ['join_group'],
                actions: ['download_file'],
                status: 'pending'
            }
        ];
    }
    
    setupEventListeners() {
        // Listen for step completion events
        document.addEventListener('stepCompleted', (event) => {
            this.completeStep(event.detail.stepId);
        });
        
        // Listen for step failure events
        document.addEventListener('stepFailed', (event) => {
            this.failStep(event.detail.stepId, event.detail.error);
        });
        
        // Listen for system status updates
        document.addEventListener('systemStatusUpdate', (event) => {
            this.updateSystemStatus(event.detail.status);
        });
    }
    
    renderFlowchart() {
        const flowchart = document.getElementById('flowchart');
        flowchart.innerHTML = '';
        
        // Add progress indicator
        this.renderProgressIndicator(flowchart);
        
        // Render steps
        this.steps.forEach((step, index) => {
            this.renderStep(flowchart, step, index);
        });
        
        // Connections hidden in grid layout
        
        // Add tooltips
        this.initializeTooltips();
    }
    
    renderProgressIndicator(container) {
        const progress = document.createElement('div');
        progress.className = 'flowchart-progress';
        progress.innerHTML = `
            <i class="fas fa-tasks"></i>
            <span>${this.currentStep}/${this.steps.length} Steps Completed</span>
        `;
        container.appendChild(progress);
    }
    
    renderStep(container, step, index) {
        const stepElement = document.createElement('div');
        stepElement.className = `flowchart-step step-${index + 1}`;
        stepElement.id = `step-${step.id}`;
        stepElement.dataset.stepId = step.id;
        
        // Grid layout handles positioning
        
        // Set status classes
        stepElement.classList.add(step.status);
        
        // Add click handler
        if (this.canExecuteStep(step)) {
            stepElement.classList.add('clickable');
            stepElement.addEventListener('click', () => this.executeStep(step));
        }
        
        stepElement.innerHTML = `
            <i class="${step.icon}"></i>
            <div class="step-title">${step.title}</div>
            <div class="step-description">${step.description}</div>
            <div class="step-status">${this.getStatusText(step.status)}</div>
        `;
        
        // Add tooltip
        stepElement.setAttribute('data-tooltip', this.getStepTooltip(step));
        
        container.appendChild(stepElement);
        
        // Animate step appearance
        setTimeout(() => {
            stepElement.classList.add('animate-in');
        }, index * 100);
    }
    
    renderConnections(container) {
        const connections = [
            { from: 'step-1', to: 'step-2', class: 'connection-1-2' },
            { from: 'step-2', to: 'step-3', class: 'connection-2-3' },
            { from: 'step-3', to: 'step-4', class: 'connection-3-4' },
            { from: 'step-4', to: 'step-5', class: 'connection-4-5' },
            { from: 'step-5', to: 'step-6', class: 'connection-5-6' }
        ];
        
        connections.forEach(conn => {
            const connection = document.createElement('div');
            connection.className = `flowchart-connection horizontal ${conn.class}`;
            
            // Set connection status based on step completion
            const fromStep = this.getStepById(conn.from.replace('step-', ''));
            const toStep = this.getStepById(conn.to.replace('step-', ''));
            
            if (fromStep && toStep) {
                if (fromStep.status === 'completed' && toStep.status !== 'pending') {
                    connection.classList.add('completed');
                } else if (fromStep.status === 'active' || toStep.status === 'active') {
                    connection.classList.add('active');
                }
            }
            
            container.appendChild(connection);
        });
    }
    
    initializeTooltips() {
        // Tooltips are handled by CSS, but we can add dynamic content here
        document.querySelectorAll('.flowchart-step').forEach(step => {
            step.addEventListener('mouseenter', () => {
                this.showStepDetails(step.dataset.stepId);
            });
            
            step.addEventListener('mouseleave', () => {
                this.hideStepDetails();
            });
        });
    }
    
    canExecuteStep(step) {
        // Check if all prerequisites are met
        return step.prerequisites.every(prereqId => {
            const prereqStep = this.getStepById(prereqId);
            return prereqStep && prereqStep.status === 'completed';
        });
    }
    
    executeStep(step) {
        if (!this.canExecuteStep(step)) {
            this.showNotification(`Cannot execute ${step.title}. Prerequisites not met.`, 'warning');
            return;
        }
        
        this.setStepStatus(step.id, 'active');
        this.showNotification(`Executing: ${step.title}`, 'info');
        
        // Dispatch step execution event
        const event = new CustomEvent('executeStep', {
            detail: { stepId: step.id, actions: step.actions }
        });
        document.dispatchEvent(event);
    }
    
    completeStep(stepId) {
        const step = this.getStepById(stepId);
        if (step) {
            this.setStepStatus(stepId, 'completed');
            this.currentStep++;
            this.updateProgress();
            this.showNotification(`${step.title} completed successfully!`, 'success');
            
            // Check if we can enable next steps
            this.updateStepAvailability();
        }
    }
    
    failStep(stepId, error) {
        const step = this.getStepById(stepId);
        if (step) {
            this.setStepStatus(stepId, 'failed');
            this.showNotification(`${step.title} failed: ${error}`, 'error');
        }
    }
    
    setStepStatus(stepId, status) {
        const step = this.getStepById(stepId);
        if (step) {
            step.status = status;
            
            const stepElement = document.getElementById(`step-${stepId}`);
            if (stepElement) {
                // Remove old status classes
                stepElement.classList.remove('pending', 'active', 'completed', 'failed');
                // Add new status class
                stepElement.classList.add(status);
                
                // Update status text
                const statusElement = stepElement.querySelector('.step-status');
                if (statusElement) {
                    statusElement.textContent = this.getStatusText(status);
                }
                
                // Add completion animation
                if (status === 'completed') {
                    stepElement.classList.add('animate-complete');
                }
            }
        }
    }
    
    updateStepAvailability() {
        this.steps.forEach(step => {
            const stepElement = document.getElementById(`step-${step.id}`);
            if (stepElement) {
                if (this.canExecuteStep(step) && step.status === 'pending') {
                    stepElement.classList.add('clickable');
                } else {
                    stepElement.classList.remove('clickable');
                }
            }
        });
    }
    
    updateProgress() {
        const progressElement = document.querySelector('.flowchart-progress span');
        if (progressElement) {
            progressElement.textContent = `${this.currentStep}/${this.steps.length} Steps Completed`;
        }
        
        // Update main progress bar
        const progressBar = document.getElementById('system-progress');
        const progressPercentage = document.getElementById('system-percentage');
        if (progressBar && progressPercentage) {
            const percentage = Math.round((this.currentStep / this.steps.length) * 100);
            progressBar.style.width = `${percentage}%`;
            progressPercentage.textContent = `${percentage}%`;
        }
    }
    
    getStepById(stepId) {
        return this.steps.find(step => step.id === stepId);
    }
    
    getStatusText(status) {
        const statusTexts = {
            'pending': 'Waiting',
            'active': 'In Progress',
            'completed': 'Completed',
            'failed': 'Failed'
        };
        return statusTexts[status] || 'Unknown';
    }
    
    getStepTooltip(step) {
        let tooltip = `${step.title}\n${step.description}`;
        
        if (step.prerequisites.length > 0) {
            tooltip += `\n\nPrerequisites: ${step.prerequisites.join(', ')}`;
        }
        
        if (step.actions.length > 0) {
            tooltip += `\n\nActions: ${step.actions.join(', ')}`;
        }
        
        return tooltip;
    }
    
    showStepDetails(stepId) {
        const step = this.getStepById(stepId);
        if (step) {
            // Update current step info panel
            const stepInfo = document.getElementById('current-step-info');
            if (stepInfo) {
                stepInfo.innerHTML = `
                    <h4>${step.title}</h4>
                    <p>${step.description}</p>
                    <p><strong>Status:</strong> ${this.getStatusText(step.status)}</p>
                    ${step.prerequisites.length > 0 ? `<p><strong>Prerequisites:</strong> ${step.prerequisites.join(', ')}</p>` : ''}
                    ${step.actions.length > 0 ? `<p><strong>Actions:</strong> ${step.actions.join(', ')}</p>` : ''}
                `;
            }
        }
    }
    
    hideStepDetails() {
        // Reset current step info to default
        const stepInfo = document.getElementById('current-step-info');
        if (stepInfo) {
            const currentStep = this.steps.find(step => step.status === 'active');
            if (currentStep) {
                this.showStepDetails(currentStep.id);
            } else {
                stepInfo.innerHTML = '<p>Hover over a step to see details</p>';
            }
        }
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
    
    resetFlowchart() {
        this.currentStep = 0;
        this.steps.forEach(step => {
            step.status = 'pending';
        });
        this.renderFlowchart();
        this.showNotification('Flowchart reset', 'info');
    }
    
    getCurrentStep() {
        return this.steps.find(step => step.status === 'active');
    }
    
    getCompletedSteps() {
        return this.steps.filter(step => step.status === 'completed');
    }
    
    getFailedSteps() {
        return this.steps.filter(step => step.status === 'failed');
    }
}

// Initialize flowchart manager
let flowchartManager;
document.addEventListener('DOMContentLoaded', () => {
    flowchartManager = new FlowchartManager();
});

// Export for use in other modules
window.FlowchartManager = FlowchartManager;
