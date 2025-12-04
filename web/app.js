// Fresh Smart Farm Guard Dashboard - Main Application Logic
class FarmGuardDashboard {
    constructor() {
        this.vercelApiUrl = ''; // Will be set after Vercel deployment
        this.stream = null;
        this.photoCount = 0;
        this.lastCapture = null;
        this.systemStatus = 'offline';
        this.updateInterval = null;
        
        this.initializeElements();
        this.bindEvents();
        this.initializeSystem();
    }

    // Initialize DOM elements
    initializeElements() {
        // Status elements
        this.systemStatusEl = document.getElementById('systemStatus');
        this.statusTextEl = document.getElementById('statusText');
        
        // Camera elements
        this.webcamEl = document.getElementById('webcam');
        this.photoCanvasEl = document.getElementById('photoCanvas');
        this.cameraStatusEl = document.getElementById('cameraStatus');
        this.photoCountEl = document.getElementById('photoCount');
        this.lastCaptureEl = document.getElementById('lastCapture');
        
        // Control buttons
        this.buzzerOnBtn = document.getElementById('buzzerOn');
        this.buzzerOffBtn = document.getElementById('buzzerOff');
        this.testBuzzerBtn = document.getElementById('testBuzzer');
        this.startCameraBtn = document.getElementById('startCamera');
        this.capturePhotoBtn = document.getElementById('capturePhoto');
        this.stopCameraBtn = document.getElementById('stopCamera');
        
        // Dashboard elements
        this.totalAlertsEl = document.getElementById('totalAlerts');
        this.lastAlertEl = document.getElementById('lastAlert');
        this.pendingPhotosEl = document.getElementById('pendingPhotos');
        this.alertsListEl = document.getElementById('alertsList');
        
        this.totalPhotosEl = document.getElementById('totalPhotos');
        this.threatsDetectedEl = document.getElementById('threatsDetected');
        this.lastAnalysisEl = document.getElementById('lastAnalysis');
        this.resultsListEl = document.getElementById('resultsList');
        
        this.logsCountEl = document.getElementById('logsCount');
        this.logsListEl = document.getElementById('logsList');
        this.clearLogsBtn = document.getElementById('clearLogs');
        
        // Overlay elements
        this.loadingOverlay = document.getElementById('loadingOverlay');
        this.toast = document.getElementById('toast');
        this.toastMessage = document.getElementById('toastMessage');
        this.toastClose = document.getElementById('toastClose');
    }

    // Bind event listeners
    bindEvents() {
        // Buzzer controls
        this.buzzerOnBtn.addEventListener('click', () => this.controlBuzzer('on'));
        this.buzzerOffBtn.addEventListener('click', () => this.controlBuzzer('off'));
        this.testBuzzerBtn.addEventListener('click', () => this.controlBuzzer('test'));
        
        // Camera controls
        this.startCameraBtn.addEventListener('click', () => this.startCamera());
        this.capturePhotoBtn.addEventListener('click', () => this.capturePhoto());
        this.stopCameraBtn.addEventListener('click', () => this.stopCamera());
        
        // System controls
        this.clearLogsBtn.addEventListener('click', () => this.clearLogs());
        this.toastClose.addEventListener('click', () => this.hideToast());
        
        // Enable/disable buttons based on camera state
        this.updateCameraButtons(false);
    }

    // Initialize system
    async initializeSystem() {
        try {
            this.showLoading('Initializing system...');
            
            // For now, just show system ready (Vercel URL will be set after deployment)
            this.updateSystemStatus('online', 'System ready - waiting for Vercel deployment');
            this.hideLoading();
            
            this.showToast('System initialized! Deploy to Vercel to enable full functionality.', 'info');
            
        } catch (error) {
            console.error('System initialization failed:', error);
            this.updateSystemStatus('error', 'Initialization failed');
            this.hideLoading();
            this.showToast('System initialization failed!', 'error');
        }
    }

    // Camera control methods
    async startCamera() {
        try {
            this.showLoading('Starting camera...');
            
            const constraints = {
                video: {
                    width: { ideal: 640 },
                    height: { ideal: 480 },
                    facingMode: 'environment'
                }
            };
            
            this.stream = await navigator.mediaDevices.getUserMedia(constraints);
            this.webcamEl.srcObject = this.stream;
            
            this.updateCameraButtons(true);
            this.updateCameraStatus('Camera active');
            
            this.hideLoading();
            this.showToast('Camera started successfully!', 'success');
            
        } catch (error) {
            console.error('Failed to start camera:', error);
            this.hideLoading();
            this.showToast('Failed to start camera!', 'error');
        }
    }

    stopCamera() {
        if (this.stream) {
            this.stream.getTracks().forEach(track => track.stop());
            this.stream = null;
            this.webcamEl.srcObject = null;
        }
        
        this.updateCameraButtons(false);
        this.updateCameraStatus('Camera stopped');
        this.showToast('Camera stopped', 'info');
    }

    async capturePhoto() {
        if (!this.stream) {
            this.showToast('Please start camera first!', 'warning');
            return;
        }

        try {
            this.showLoading('Capturing photo...');
            
            // Capture frame from video
            const context = this.photoCanvasEl.getContext('2d');
            this.photoCanvasEl.width = this.webcamEl.videoWidth;
            this.photoCanvasEl.height = this.webcamEl.videoHeight;
            context.drawImage(this.webcamEl, 0, 0);
            
            // Convert to base64
            const photoData = this.photoCanvasEl.toDataURL('image/jpeg', 0.8);
            
            // For now, just log the capture (Vercel integration will be added after deployment)
            this.addSystemLog('Photo captured', {
                size: photoData.length,
                timestamp: new Date().toISOString()
            });
            
            // Update UI
            this.photoCount++;
            this.lastCapture = new Date();
            this.updatePhotoInfo();
            
            this.hideLoading();
            this.showToast('Photo captured! Vercel integration pending.', 'success');
            
        } catch (error) {
            console.error('Failed to capture photo:', error);
            this.hideLoading();
            this.showToast('Failed to capture photo!', 'error');
        }
    }

    // Buzzer control (placeholder until Vercel is deployed)
    async controlBuzzer(action, source = 'manual') {
        try {
            this.showLoading(`Controlling buzzer: ${action}...`);
            
            // For now, just log the action (Vercel integration will be added after deployment)
            this.addSystemLog(`Buzzer ${action}`, {
                source: source,
                timestamp: new Date().toISOString()
            });
            
            this.hideLoading();
            this.showToast(`Buzzer ${action} logged! Vercel integration pending.`, 'success');
            
        } catch (error) {
            console.error('Buzzer control failed:', error);
            this.hideLoading();
            this.showToast(`Buzzer control failed: ${error.message}`, 'error');
        }
    }

    // Update camera buttons state
    updateCameraButtons(cameraActive) {
        this.startCameraBtn.disabled = cameraActive;
        this.capturePhotoBtn.disabled = !cameraActive;
        this.stopCameraBtn.disabled = !cameraActive;
    }

    // Update camera status
    updateCameraStatus(status) {
        this.cameraStatusEl.textContent = status;
    }

    // Update photo information
    updatePhotoInfo() {
        this.photoCountEl.textContent = `Photos: ${this.photoCount}`;
        this.lastCaptureEl.textContent = `Last: ${this.lastCapture ? 
            this.lastCapture.toLocaleTimeString() : 'Never'}`;
    }

    // Update system status
    updateSystemStatus(status, text) {
        this.systemStatus = status;
        this.systemStatusEl.className = `status-dot ${status}`;
        this.statusTextEl.textContent = text;
    }

    // Add system log
    addSystemLog(message, details = {}) {
        const logEntry = {
            id: Date.now(),
            timestamp: new Date(),
            message: message,
            details: details
        };
        
        // Add to logs list
        const logElement = document.createElement('div');
        logElement.className = 'log-entry';
        logElement.innerHTML = `
            <div class="log-time">${logEntry.timestamp.toLocaleTimeString()}</div>
            <div class="log-message">${logEntry.message}</div>
            ${details.action ? `<div class="log-details">Action: ${details.action}</div>` : ''}
        `;
        
        this.logsListEl.insertBefore(logElement, this.logsListEl.firstChild);
        
        // Update logs count
        const currentCount = parseInt(this.logsCountEl.textContent.match(/\d+/)[0]) || 0;
        this.logsCountEl.innerHTML = `Logs: <span id="logsCount">${currentCount + 1}</span>`;
        
        // Keep only last 20 logs
        const logs = this.logsListEl.querySelectorAll('.log-entry');
        if (logs.length > 20) {
            logs[logs.length - 1].remove();
        }
    }

    // Clear logs
    clearLogs() {
        this.logsListEl.innerHTML = '<div class="no-logs">No system activity yet</div>';
        this.logsCountEl.innerHTML = 'Logs: <span id="logsCount">0</span>';
        this.showToast('System logs cleared', 'info');
    }

    // Show loading overlay
    showLoading(message = 'Processing...') {
        this.loadingOverlay.querySelector('p').textContent = message;
        this.loadingOverlay.classList.add('show');
    }

    // Hide loading overlay
    hideLoading() {
        this.loadingOverlay.classList.remove('show');
    }

    // Show toast notification
    showToast(message, type = 'info') {
        this.toastMessage.textContent = message;
        this.toast.classList.add('show');
        
        // Auto-hide after 5 seconds
        setTimeout(() => {
            this.hideToast();
        }, 5000);
    }

    // Hide toast notification
    hideToast() {
        this.toast.classList.remove('show');
    }
}

// Initialize dashboard when DOM is loaded
document.addEventListener('DOMContentLoaded', () => {
    window.farmGuardDashboard = new FarmGuardDashboard();
});
