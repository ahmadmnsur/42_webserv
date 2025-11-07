// Simplified Cookie Demo JavaScript
class CookieDemo {
    constructor() {
        this.testStats = {
            run: 0,
            passed: 0,
            failed: 0
        };
        this.monitoringInterval = null;
        this.previousCookies = new Map();
        
        this.init();
    }
    
    init() {
        this.bindEvents();
        this.updateDisplay();
        this.displayCurrentHost();
    }
    
    bindEvents() {
        // Set cookie form
        document.getElementById('setCookieForm').addEventListener('submit', (e) => {
            e.preventDefault();
            this.setCookieViaServer();
        });
        
        // Delete cookie form
        document.getElementById('deleteCookieForm').addEventListener('submit', (e) => {
            e.preventDefault();
            this.deleteSingleCookie();
        });
    }
    
    displayCurrentHost() {
        const hostElement = document.getElementById('currentHost');
        if (hostElement) {
            hostElement.textContent = window.location.host || 'localhost:8080';
        }
    }
    
    updateTestStats() {
        document.getElementById('testsRun').textContent = this.testStats.run;
        document.getElementById('testsPassed').textContent = this.testStats.passed;
        document.getElementById('testsFailed').textContent = this.testStats.failed;
    }
    
    logResult(elementId, message, type = 'info') {
        const element = document.getElementById(elementId);
        if (element) {
            element.className = `result ${type}`;
            element.textContent = message;
        }
        
        this.testStats.run++;
        if (type === 'success') this.testStats.passed++;
        if (type === 'error') this.testStats.failed++;
        
        this.updateTestStats();
    }
    
    async makeRequest(method, url, data = null, headers = {}) {
        const options = {
            method: method,
            headers: {
                'Content-Type': 'application/x-www-form-urlencoded',
                ...headers
            }
        };
        
        if (data && method !== 'GET') {
            if (typeof data === 'object') {
                options.body = new URLSearchParams(data).toString();
            } else {
                options.body = data;
            }
        }
        
        try {
            const response = await fetch(url, options);
            const responseData = {
                status: response.status,
                statusText: response.statusText,
                headers: Object.fromEntries(response.headers.entries()),
                body: await response.text()
            };
            
            return responseData;
        } catch (error) {
            throw new Error(`Network error: ${error.message}`);
        }
    }
    
    // Cookie Setting Functions
    async setCookieViaServer() {
        const name = document.getElementById('cookieName').value;
        const value = document.getElementById('cookieValue').value;
        const expiry = document.getElementById('cookieExpiry').value;

        const data = {
            action: 'set_cookie',
            name: name,
            value: value,
            max_age: expiry * 60, // Convert minutes to seconds
            http_only: '0', // Always make cookies visible to JavaScript
            secure: '0'     // No security flags
        };

        try {
            // Use proper cookie API to set real HTTP cookies
            const response = await this.makeRequest('POST', '/cookie-api', data);

            if (response.status === 200) {
                this.logResult('setCookieResult',
                    `✅ Cookie "${name}" set successfully!\n` +
                    `Value: ${value}\n` +
                    `Expires: ${expiry > 0 ? expiry + ' minutes' : 'session'}\n\n` +
                    `Server Response: ${response.statusText}`, 'success');

                // Add manual log entry for monitoring if monitoring is active
                if (this.monitoringInterval) {
                    this.addLogEntry('Set', name, value, 'Created', 'success');
                }
            } else {
                this.logResult('setCookieResult',
                    `❌ Failed to set cookie: ${response.status} ${response.statusText}\n` +
                    `Response: ${response.body}`, 'error');
            }
        } catch (error) {
            this.logResult('setCookieResult',
                `❌ Error setting cookie: ${error.message}`, 'error');
        }
    }
    
    // Cookie Deletion Functions
    async deleteSingleCookie() {
        const name = document.getElementById('deleteCookieName').value;

        if (!name) {
            this.logResult('deleteCookieResult', '❌ Please enter a cookie name', 'error');
            return;
        }

        try {
            // Use proper cookie API to delete the HTTP cookie
            const response = await this.makeRequest('POST', '/cookie-api', {
                action: 'delete_cookie',
                name: name,
                path: '/'
            });

            if (response.status === 200) {
                this.logResult('deleteCookieResult',
                    `✅ Cookie "${name}" deleted successfully!\n` +
                    `Server Response: ${response.body}`, 'success');

                // Add manual log entry for monitoring if monitoring is active
                if (this.monitoringInterval) {
                    this.addLogEntry('Deleted', name, '', 'Removed', 'error');
                }

                // Clear the input field
                document.getElementById('deleteCookieName').value = '';
            } else {
                this.logResult('deleteCookieResult',
                    `❌ Failed to delete cookie: ${response.status} ${response.statusText}`, 'error');
            }
        } catch (error) {
            this.logResult('deleteCookieResult',
                `❌ Error deleting cookie: ${error.message}`, 'error');
        }
    }
    
    async clearAllCookies() {
        try {
            // Get all current cookies from browser
            const cookies = this.parseCookies();
            const cookieNames = Array.from(cookies.keys());

            // Delete each cookie via server API
            for (const name of cookieNames) {
                try {
                    await this.makeRequest('POST', '/cookie-api', {
                        action: 'delete_cookie',
                        name: name,
                        path: '/'
                    });
                } catch (error) {
                    console.warn(`Failed to delete cookie ${name}: ${error.message}`);
                }
            }

            this.logResult('deleteCookieResult',
                `✅ All cookies cleared!\n` +
                `Cookies deleted: ${cookieNames.length}\n` +
                `Method: Server-side deletion via cookie-api`, 'success');

            // Add manual log entry for monitoring if monitoring is active
            if (this.monitoringInterval) {
                this.addLogEntry('Cleared', 'All', '', 'All cookies removed', 'error');
            }
        } catch (error) {
            this.logResult('deleteCookieResult',
                `❌ Error clearing cookies: ${error.message}`, 'error');
        }
    }
    
    // Cookie Monitoring Functions
    startCookieMonitoring() {
        if (this.monitoringInterval) {
            this.stopCookieMonitoring();
        }
        
        this.previousCookies = this.parseCookies();
        this.addLogEntry('System', 'Monitoring started', '', '', 'success');
        
        this.monitoringInterval = setInterval(() => {
            this.checkCookieChanges();
        }, 1000);
    }
    
    stopCookieMonitoring() {
        if (this.monitoringInterval) {
            clearInterval(this.monitoringInterval);
            this.monitoringInterval = null;
            this.addLogEntry('System', 'Monitoring stopped', '', '', 'error');
        }
    }
    
    checkCookieChanges() {
        const currentCookies = this.parseCookies();
        
        // Check for new cookies
        for (const [name, value] of currentCookies) {
            if (!this.previousCookies.has(name)) {
                this.addLogEntry('Added', name, value, 'New cookie', 'success');
            } else if (this.previousCookies.get(name) !== value) {
                this.addLogEntry('Modified', name, value, 'Value changed', 'warning');
            }
        }
        
        // Check for deleted cookies
        for (const [name, value] of this.previousCookies) {
            if (!currentCookies.has(name)) {
                this.addLogEntry('Deleted', name, value, 'Cookie removed', 'error');
            }
        }
        
        this.previousCookies = new Map(currentCookies);
    }
    
    addLogEntry(action, name, value, attributes, type = 'info') {
        const logContainer = document.getElementById('cookieLog');
        const timestamp = new Date().toLocaleTimeString();
        
        // Remove "no data" message if present
        const noData = logContainer.querySelector('.no-data');
        if (noData) {
            noData.remove();
        }
        
        const logEntry = document.createElement('div');
        logEntry.className = `log-entry ${type}`;
        logEntry.innerHTML = `
            <span>${timestamp}</span>
            <span>${action}</span>
            <span>${this.escapeHtml(name)}</span>
            <span>${this.escapeHtml(value.substring(0, 20))}${value.length > 20 ? '...' : ''}</span>
            <span>${attributes}</span>
        `;
        
        logContainer.appendChild(logEntry);
        
        // Auto-scroll to bottom
        logContainer.scrollTop = logContainer.scrollHeight;
        
        // Limit log entries to prevent memory issues
        const entries = logContainer.querySelectorAll('.log-entry');
        if (entries.length > 100) {
            entries[0].remove();
        }
    }
    
    clearCookieLog() {
        const logContainer = document.getElementById('cookieLog');
        logContainer.innerHTML = '<p class="no-data">Log cleared. Start monitoring to see cookie changes.</p>';
    }
    
    parseCookies() {
        const cookies = new Map();
        if (document.cookie) {
            document.cookie.split(';').forEach(cookie => {
                const [name, value] = cookie.trim().split('=');
                if (name && value) {
                    cookies.set(name, decodeURIComponent(value));
                }
            });
        }
        return cookies;
    }
    
    // Utility Functions
    escapeHtml(text) {
        const div = document.createElement('div');
        div.textContent = text;
        return div.innerHTML;
    }
    
    updateDisplay() {
        this.updateTestStats();
    }
}

// Initialize the demo when DOM is loaded
document.addEventListener('DOMContentLoaded', () => {
    window.cookieDemo = new CookieDemo();
});

// Global functions for buttons
function clearAllCookies() {
    window.cookieDemo.clearAllCookies();
}

function startCookieMonitoring() {
    window.cookieDemo.startCookieMonitoring();
}

function stopCookieMonitoring() {
    window.cookieDemo.stopCookieMonitoring();
}

function clearCookieLog() {
    window.cookieDemo.clearCookieLog();
}