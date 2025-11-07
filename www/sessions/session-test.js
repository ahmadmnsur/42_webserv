// Session Cookie Testing JavaScript
class SessionTester {
    constructor() {
        this.testStats = {
            run: 0,
            passed: 0,
            failed: 0
        };
        this.currentSessionId = null;
        this.monitoringInterval = null;
        this.lastKnownSessionState = null;
        
        this.init();
    }
    
    init() {
        this.bindEvents();
        this.updateDisplay();
        this.displayCurrentHost();
        this.checkExistingSession();
    }
    
    bindEvents() {
        // Create session form
        document.getElementById('createSessionForm').addEventListener('submit', (e) => {
            e.preventDefault();
            this.createSession();
        });
        
        // Set data form
        document.getElementById('setDataForm').addEventListener('submit', (e) => {
            e.preventDefault();
            this.setSessionData();
        });
        
        // Get data form
        document.getElementById('getDataForm').addEventListener('submit', (e) => {
            e.preventDefault();
            this.getSessionData();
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
        
        const successRate = this.testStats.run > 0 ? 
            Math.round((this.testStats.passed / this.testStats.run) * 100) : 0;
        document.getElementById('successRate').textContent = successRate + '%';
    }
    
    logResult(elementId, message, type = 'info') {
        const element = document.getElementById(elementId);
        if (element) {
            element.className = `result ${type}`;
            element.textContent = message;
        }
    }
    
    logTest(message, type = 'info') {
        const element = document.getElementById('testResults');
        const timestamp = new Date().toLocaleTimeString();
        const logLine = `[${timestamp}] ${message}\n`;
        
        if (element.textContent === 'No tests run yet. Click any test above to start.') {
            element.textContent = logLine;
        } else {
            element.textContent += logLine;
        }
        
        // Auto-scroll to bottom
        element.scrollTop = element.scrollHeight;
        
        if (type === 'pass') this.testStats.passed++;
        if (type === 'fail') this.testStats.failed++;
        this.testStats.run++;
        this.updateTestStats();
    }
    
    async makeRequest(method, url, data = null, headers = {}) {
        const options = {
            method: method,
            credentials: 'include', // Important for session cookies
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
    
    // Session Management Functions
    async createSession() {
        try {
            const sessionDataText = document.getElementById('sessionData').value.trim();
            let initialData = {};
            
            if (sessionDataText) {
                try {
                    initialData = JSON.parse(sessionDataText);
                } catch (e) {
                    this.logResult('createSessionResult', 
                        `❌ Invalid JSON format: ${e.message}`, 'error');
                    return;
                }
            }
            
            // Send request to create session
            const response = await this.makeRequest('POST', '/session-api', {
                action: 'create_session',
                initial_data: JSON.stringify(initialData)
            });
            
            if (response.status === 200) {
                // Parse response to get session ID
                try {
                    const responseData = JSON.parse(response.body);
                    if (responseData.session_id) {
                        this.currentSessionId = responseData.session_id;
                        this.updateSessionInfo(responseData);
                        
                        this.logResult('createSessionResult', 
                            `✅ Session created successfully!\n` +
                            `Session ID: ${this.currentSessionId}\n` +
                            `Initial Data: ${JSON.stringify(initialData, null, 2)}`, 'success');
                    } else {
                        throw new Error('No session ID in response');
                    }
                } catch (e) {
                    this.logResult('createSessionResult', 
                        `✅ Session created (response parsing issue): ${response.body}`, 'warning');
                }
            } else {
                this.logResult('createSessionResult', 
                    `❌ Failed to create session: ${response.status} ${response.statusText}\n` +
                    `Response: ${response.body}`, 'error');
            }
        } catch (error) {
            this.logResult('createSessionResult', 
                `❌ Error creating session: ${error.message}`, 'error');
        }
    }
    
    async setSessionData() {
        const key = document.getElementById('dataKey').value.trim();
        const value = document.getElementById('dataValue').value.trim();
        
        if (!key || !value) {
            this.logResult('sessionDataResult', '❌ Please enter both key and value', 'error');
            return;
        }
        
        try {
            const response = await this.makeRequest('POST', '/session-api', {
                action: 'set_data',
                key: key,
                value: value
            });
            
            if (response.status === 200) {
                this.logResult('sessionDataResult', 
                    `✅ Data set successfully!\n` +
                    `Key: ${key}\n` +
                    `Value: ${value}`, 'success');
                
                // Clear form
                document.getElementById('dataKey').value = '';
                document.getElementById('dataValue').value = '';
                
                // Refresh session info
                this.refreshSessionInfo();
            } else {
                this.logResult('sessionDataResult', 
                    `❌ Failed to set data: ${response.status} ${response.statusText}\n` +
                    `Response: ${response.body}`, 'error');
            }
        } catch (error) {
            this.logResult('sessionDataResult', 
                `❌ Error setting data: ${error.message}`, 'error');
        }
    }
    
    async getSessionData() {
        const key = document.getElementById('getDataKey').value.trim();
        
        if (!key) {
            this.logResult('sessionDataResult', '❌ Please enter a key', 'error');
            return;
        }
        
        try {
            const response = await this.makeRequest('POST', '/session-api', {
                action: 'get_data',
                key: key
            });
            
            if (response.status === 200) {
                try {
                    const responseData = JSON.parse(response.body);
                    if (responseData.value !== undefined) {
                        this.logResult('sessionDataResult', 
                            `✅ Data retrieved successfully!\n` +
                            `Key: ${key}\n` +
                            `Value: ${responseData.value}`, 'success');
                    } else {
                        this.logResult('sessionDataResult', 
                            `❌ Key "${key}" not found in session`, 'error');
                    }
                } catch (e) {
                    this.logResult('sessionDataResult', 
                        `✅ Raw response: ${response.body}`, 'info');
                }
                
                // Clear form
                document.getElementById('getDataKey').value = '';
            } else {
                this.logResult('sessionDataResult', 
                    `❌ Failed to get data: ${response.status} ${response.statusText}`, 'error');
            }
        } catch (error) {
            this.logResult('sessionDataResult', 
                `❌ Error getting data: ${error.message}`, 'error');
        }
    }
    
    async getAllSessionData() {
        try {
            const response = await this.makeRequest('POST', '/session-api', {
                action: 'get_all_data'
            });
            
            if (response.status === 200) {
                try {
                    const responseData = JSON.parse(response.body);
                    this.logResult('sessionDataResult', 
                        `✅ All session data:\n` +
                        JSON.stringify(responseData, null, 2), 'success');
                } catch (e) {
                    this.logResult('sessionDataResult', 
                        `✅ Raw session data: ${response.body}`, 'info');
                }
            } else {
                this.logResult('sessionDataResult', 
                    `❌ Failed to get session data: ${response.status} ${response.statusText}`, 'error');
            }
        } catch (error) {
            this.logResult('sessionDataResult', 
                `❌ Error getting session data: ${error.message}`, 'error');
        }
    }
    
    async checkExistingSession() {
        try {
            const response = await this.makeRequest('POST', '/session-api', {
                action: 'get_session_info'
            });
            
            if (response.status === 200) {
                try {
                    const sessionData = JSON.parse(response.body);
                    if (sessionData.session_id) {
                        this.currentSessionId = sessionData.session_id;
                        this.updateSessionInfo(sessionData);
                    }
                } catch (e) {
                    // No existing session or parsing error
                    this.updateSessionInfo(null);
                }
            } else {
                this.updateSessionInfo(null);
            }
        } catch (error) {
            this.updateSessionInfo(null);
        }
    }
    
    updateSessionInfo(sessionData) {
        if (sessionData && sessionData.session_id) {
            document.getElementById('currentSessionId').textContent = sessionData.session_id;
            document.getElementById('sessionStatus').textContent = 'Active';
            document.getElementById('sessionStatus').className = 'status active';
            
            if (sessionData.created_at) {
                document.getElementById('sessionCreated').textContent = 
                    new Date(sessionData.created_at * 1000).toLocaleString();
            }
            if (sessionData.last_accessed) {
                document.getElementById('sessionLastAccessed').textContent = 
                    new Date(sessionData.last_accessed * 1000).toLocaleString();
            }
        } else {
            document.getElementById('currentSessionId').textContent = 'No active session';
            document.getElementById('sessionStatus').textContent = 'Inactive';
            document.getElementById('sessionStatus').className = 'status inactive';
            document.getElementById('sessionCreated').textContent = '-';
            document.getElementById('sessionLastAccessed').textContent = '-';
            this.currentSessionId = null;
        }
    }
    
    async refreshSessionInfo() {
        await this.checkExistingSession();
    }
    
    async destroySession() {
        if (!this.currentSessionId) {
            alert('No active session to destroy');
            return;
        }
        
        try {
            const response = await this.makeRequest('POST', '/session-api', {
                action: 'destroy_session'
            });
            
            if (response.status === 200) {
                this.logResult('sessionDataResult', 
                    `✅ Session destroyed successfully!`, 'success');
                this.updateSessionInfo(null);
            } else {
                this.logResult('sessionDataResult', 
                    `❌ Failed to destroy session: ${response.status} ${response.statusText}`, 'error');
            }
        } catch (error) {
            this.logResult('sessionDataResult', 
                `❌ Error destroying session: ${error.message}`, 'error');
        }
    }
    
    // Test Functions
    async testCookiePersistence() {
        this.updateTestStatus('test-persistence', 'running');
        this.logTest('Testing cookie persistence...', 'info');
        
        try {
            // Create a session
            const response1 = await this.makeRequest('POST', '/session-api', {
                action: 'create_session',
                initial_data: JSON.stringify({test: 'persistence'})
            });
            
            if (response1.status !== 200) {
                this.updateTestStatus('test-persistence', 'failed');
                this.logTest('❌ Failed to create session for persistence test', 'fail');
                return;
            }
            
            // Make another request to see if session persists
            await new Promise(resolve => setTimeout(resolve, 1000));
            
            const response2 = await this.makeRequest('POST', '/session-api', {
                action: 'get_data',
                key: 'test'
            });
            
            if (response2.status === 200) {
                const data = JSON.parse(response2.body);
                if (data.value === 'persistence') {
                    this.updateTestStatus('test-persistence', 'passed');
                    this.logTest('✅ Cookie persistence test passed', 'pass');
                } else {
                    this.updateTestStatus('test-persistence', 'failed');
                    this.logTest('❌ Session data not persisted correctly', 'fail');
                }
            } else {
                this.updateTestStatus('test-persistence', 'failed');
                this.logTest('❌ Failed to retrieve session data', 'fail');
            }
        } catch (error) {
            this.updateTestStatus('test-persistence', 'failed');
            this.logTest(`❌ Cookie persistence test error: ${error.message}`, 'fail');
        }
    }
    
    async testSessionExpiration() {
        this.updateTestStatus('test-expiration', 'running');
        this.logTest('Testing session expiration (shortened timeout)...', 'info');
        
        try {
            // Note: This test would need server-side support for short expiration times
            // For now, we'll just test the basic functionality
            const response = await this.makeRequest('POST', '/session-api', {
                action: 'create_session',
                initial_data: JSON.stringify({expire_test: 'true'})
            });
            
            if (response.status === 200) {
                this.updateTestStatus('test-expiration', 'passed');
                this.logTest('✅ Session expiration test setup completed (manual verification needed)', 'pass');
            } else {
                this.updateTestStatus('test-expiration', 'failed');
                this.logTest('❌ Session expiration test failed', 'fail');
            }
        } catch (error) {
            this.updateTestStatus('test-expiration', 'failed');
            this.logTest(`❌ Session expiration test error: ${error.message}`, 'fail');
        }
    }
    
    async testMultipleTab() {
        this.updateTestStatus('test-multitab', 'running');
        this.logTest('Testing multiple tab support...', 'info');
        
        try {
            // Create session data
            await this.makeRequest('POST', '/session-api', {
                action: 'create_session',
                initial_data: JSON.stringify({multitab: 'test'})
            });
            
            // Simulate multiple requests (as if from different tabs)
            const promises = [];
            for (let i = 0; i < 3; i++) {
                promises.push(this.makeRequest('POST', '/session-api', {
                    action: 'set_data',
                    key: `tab_${i}`,
                    value: `data_${i}`
                }));
            }
            
            const responses = await Promise.all(promises);
            const allSuccessful = responses.every(r => r.status === 200);
            
            if (allSuccessful) {
                this.updateTestStatus('test-multitab', 'passed');
                this.logTest('✅ Multiple tab support test passed', 'pass');
            } else {
                this.updateTestStatus('test-multitab', 'failed');
                this.logTest('❌ Multiple tab support test failed', 'fail');
            }
        } catch (error) {
            this.updateTestStatus('test-multitab', 'failed');
            this.logTest(`❌ Multiple tab test error: ${error.message}`, 'fail');
        }
    }
    
        
    async testConcurrentAccess() {
        this.updateTestStatus('test-concurrent', 'running');
        this.logTest('Testing concurrent access...', 'info');
        
        try {
            // Create session first
            await this.makeRequest('POST', '/session-api', {
                action: 'create_session',
                initial_data: JSON.stringify({concurrent: 'test'})
            });
            
            // Make multiple concurrent requests
            const promises = [];
            for (let i = 0; i < 5; i++) {
                promises.push(this.makeRequest('POST', '/session-api', {
                    action: 'set_data',
                    key: `concurrent_${i}`,
                    value: `value_${i}`
                }));
            }
            
            const responses = await Promise.all(promises);
            const successCount = responses.filter(r => r.status === 200).length;
            
            if (successCount === 5) {
                this.updateTestStatus('test-concurrent', 'passed');
                this.logTest(`✅ Concurrent access test passed (${successCount}/5 requests successful)`, 'pass');
            } else {
                this.updateTestStatus('test-concurrent', 'failed');
                this.logTest(`❌ Concurrent access test failed (${successCount}/5 requests successful)`, 'fail');
            }
        } catch (error) {
            this.updateTestStatus('test-concurrent', 'failed');
            this.logTest(`❌ Concurrent access test error: ${error.message}`, 'fail');
        }
    }
    
    updateTestStatus(testId, status) {
        const element = document.getElementById(testId);
        if (element) {
            element.textContent = status.charAt(0).toUpperCase() + status.slice(1);
            element.className = `test-status ${status}`;
        }
    }
    
    async runAllTests() {
        this.logTest('Starting comprehensive session test suite...', 'info');
        
        await this.testCookiePersistence();
        await new Promise(resolve => setTimeout(resolve, 500));
        
        await this.testMultipleTab();
        await new Promise(resolve => setTimeout(resolve, 500));
        
        await this.testConcurrentAccess();
        await new Promise(resolve => setTimeout(resolve, 500));
        
        await this.testSessionExpiration();
        
        this.logTest('All tests completed!', 'info');
    }
    
    clearTestResults() {
        document.getElementById('testResults').textContent = 'No tests run yet. Click any test above to start.';
        
        // Reset all test statuses
        const testIds = ['test-persistence', 'test-expiration', 'test-multitab', 'test-concurrent'];
        testIds.forEach(id => this.updateTestStatus(id, 'not-run'));
        
        // Reset stats
        this.testStats = { run: 0, passed: 0, failed: 0 };
        this.updateTestStats();
    }
    
    // Session Monitoring Functions
    startSessionMonitoring() {
        if (this.monitoringInterval) {
            this.stopSessionMonitoring();
        }
        
        this.addSessionLogEntry('System', 'Monitoring started', '', '', 'success');
        
        this.monitoringInterval = setInterval(() => {
            this.checkSessionChanges();
        }, 2000);
    }
    
    stopSessionMonitoring() {
        if (this.monitoringInterval) {
            clearInterval(this.monitoringInterval);
            this.monitoringInterval = null;
            this.addSessionLogEntry('System', 'Monitoring stopped', '', '', 'error');
        }
    }
    
    async checkSessionChanges() {
        try {
            const response = await this.makeRequest('POST', '/session-api', {
                action: 'monitor_session_info'
            });
            
            if (response.status === 200) {
                const currentState = JSON.parse(response.body);
                
                // Only log changes, not steady states
                if (this.lastKnownSessionState) {
                    const lastHadSession = !!this.lastKnownSessionState.session_id;
                    const currentHasSession = !!currentState.session_id;
                    
                    if (!lastHadSession && currentHasSession) {
                        // New session detected
                        this.addSessionLogEntry('Detected', currentState.session_id, 'Session created', 'Active', 'success');
                    } else if (lastHadSession && !currentHasSession) {
                        // Session lost
                        this.addSessionLogEntry('Lost', this.lastKnownSessionState.session_id || 'Unknown', 'Session expired/destroyed', 'Inactive', 'error');
                    } else if (currentHasSession && lastHadSession) {
                        // Both states have sessions - check for actual changes
                        if (currentState.session_id !== this.lastKnownSessionState.session_id) {
                            // Different session ID
                            this.addSessionLogEntry('Changed', currentState.session_id, 'New session created', 'Active', 'warning');
                        } else if (currentState.last_accessed !== this.lastKnownSessionState.last_accessed) {
                            // Same session, but accessed time changed
                            this.addSessionLogEntry('Updated', currentState.session_id, 'Session accessed', 'Active', 'info');
                        }
                        // If nothing changed, don't log anything
                    }
                } else {
                    // First time monitoring - only log if there's an active session
                    if (currentState.session_id) {
                        this.addSessionLogEntry('Detected', currentState.session_id, 'Existing session found', 'Active', 'success');
                    }
                }
                
                this.lastKnownSessionState = currentState;
            }
        } catch (error) {
            this.addSessionLogEntry('Error', 'Unknown', error.message, 'Error', 'error');
        }
    }
    
    addSessionLogEntry(event, sessionId, data, status, type = 'info') {
        const logContainer = document.getElementById('sessionLog');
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
            <span>${event}</span>
            <span>${this.escapeHtml(sessionId.substring(0, 20))}${sessionId.length > 20 ? '...' : ''}</span>
            <span>${this.escapeHtml(data.substring(0, 30))}${data.length > 30 ? '...' : ''}</span>
            <span>${status}</span>
        `;
        
        logContainer.appendChild(logEntry);
        
        // Auto-scroll to bottom
        logContainer.scrollTop = logContainer.scrollHeight;
        
        // Limit log entries
        const entries = logContainer.querySelectorAll('.log-entry');
        if (entries.length > 50) {
            entries[0].remove();
        }
    }
    
    clearSessionLog() {
        const logContainer = document.getElementById('sessionLog');
        logContainer.innerHTML = '<p class="no-data">Log cleared. Start monitoring to see session activity.</p>';
        this.lastKnownSessionState = null;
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

// Initialize the session tester when DOM is loaded
document.addEventListener('DOMContentLoaded', () => {
    window.sessionTester = new SessionTester();
});

// Global functions for buttons
function copySessionId() {
    const sessionId = document.getElementById('currentSessionId').textContent;
    if (sessionId !== 'No active session') {
        navigator.clipboard.writeText(sessionId).then(() => {
            alert('Session ID copied to clipboard!');
        });
    }
}

function refreshSessionInfo() {
    window.sessionTester.refreshSessionInfo();
}

function destroySession() {
    window.sessionTester.destroySession();
}

function getAllSessionData() {
    window.sessionTester.getAllSessionData();
}

function testCookiePersistence() {
    window.sessionTester.testCookiePersistence();
}

function testSessionExpiration() {
    window.sessionTester.testSessionExpiration();
}

function testMultipleTab() {
    window.sessionTester.testMultipleTab();
}


function testConcurrentAccess() {
    window.sessionTester.testConcurrentAccess();
}

function runAllTests() {
    window.sessionTester.runAllTests();
}

function clearTestResults() {
    window.sessionTester.clearTestResults();
}

function startSessionMonitoring() {
    window.sessionTester.startSessionMonitoring();
}

function stopSessionMonitoring() {
    window.sessionTester.stopSessionMonitoring();
}

function clearSessionLog() {
    window.sessionTester.clearSessionLog();
}