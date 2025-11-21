/**
 * app.js
 * IOTrix 2025 - Manager Dashboard JavaScript
 */

// ============================================================================
// CONFIGURATION
// ============================================================================

const API_BASE_URL = window.location.origin;

// ============================================================================
// STATE MANAGEMENT
// ============================================================================

let state = {
    authenticated: false,
    managerName: null,
    transactions: [],
    stats: null,
    currentFilter: 'all'
};

// ============================================================================
// DOM ELEMENTS
// ============================================================================

const elements = {
    // Sections
    loginSection: document.getElementById('login-section'),
    dashboardSection: document.getElementById('dashboard-section'),
    
    // Login
    pinInput: document.getElementById('pin-input'),
    loginBtn: document.getElementById('login-btn'),
    loginError: document.getElementById('login-error'),
    
    // Header
    currentTime: document.getElementById('current-time'),
    managerName: document.getElementById('manager-name'),
    logoutBtn: document.getElementById('logout-btn'),
    
    // Stats
    statTotalStudents: document.getElementById('stat-total-students'),
    statActiveStudents: document.getElementById('stat-active-students'),
    statTodayApproved: document.getElementById('stat-today-approved'),
    statTodayDenied: document.getElementById('stat-today-denied'),
    statTodaySuspicious: document.getElementById('stat-today-suspicious'),
    
    // Actions
    refreshBtn: document.getElementById('refresh-btn'),
    filterAll: document.getElementById('filter-all'),
    filterApproved: document.getElementById('filter-approved'),
    filterDenied: document.getElementById('filter-denied'),
    
    // Table
    transactionsTbody: document.getElementById('transactions-tbody'),
    transactionCount: document.getElementById('transaction-count')
};

// ============================================================================
// INITIALIZATION
// ============================================================================

function init() {
    console.log('Initializing Manager Dashboard...');
    
    // Set up event listeners
    setupEventListeners();
    
    // Start clock
    updateClock();
    setInterval(updateClock, 1000);
    
    // Check if already authenticated (for development)
    // In production, implement proper session management
    
    console.log('Dashboard initialized');
}

// ============================================================================
// EVENT LISTENERS
// ============================================================================

function setupEventListeners() {
    // Login
    elements.loginBtn.addEventListener('click', handleLogin);
    elements.pinInput.addEventListener('keypress', (e) => {
        if (e.key === 'Enter') {
            handleLogin();
        }
    });
    
    // Logout
    elements.logoutBtn.addEventListener('click', handleLogout);
    
    // Refresh
    elements.refreshBtn.addEventListener('click', refreshDashboard);
    
    // Filters
    elements.filterAll.addEventListener('click', () => setFilter('all'));
    elements.filterApproved.addEventListener('click', () => setFilter('approved'));
    elements.filterDenied.addEventListener('click', () => setFilter('denied'));
}

// ============================================================================
// AUTHENTICATION
// ============================================================================

async function handleLogin() {
    const pin = elements.pinInput.value.trim();
    
    if (!pin) {
        showLoginError('Please enter your PIN');
        return;
    }
    
    // Disable button during login
    elements.loginBtn.disabled = true;
    elements.loginBtn.textContent = 'Logging in...';
    
    try {
        const response = await fetch(`${API_BASE_URL}/api/manager-login`, {
            method: 'POST',
            headers: {
                'Content-Type': 'application/json'
            },
            body: JSON.stringify({ pin })
        });
        
        const data = await response.json();
        
        if (data.success) {
            state.authenticated = true;
            state.managerName = data.username;
            showDashboard();
            elements.pinInput.value = '';
        } else {
            showLoginError(data.message || 'Invalid PIN');
        }
    } catch (error) {
        console.error('Login error:', error);
        showLoginError('Connection error. Please check if the server is running.');
    } finally {
        elements.loginBtn.disabled = false;
        elements.loginBtn.textContent = 'Login';
    }
}

function handleLogout() {
    state.authenticated = false;
    state.managerName = null;
    
    // Hide dashboard, show login
    elements.dashboardSection.classList.add('hidden');
    elements.loginSection.classList.remove('hidden');
    elements.managerName.classList.add('hidden');
    elements.logoutBtn.classList.add('hidden');
}

function showLoginError(message) {
    elements.loginError.textContent = message;
    elements.loginError.classList.remove('hidden');
    
    // Hide error after 3 seconds
    setTimeout(() => {
        elements.loginError.classList.add('hidden');
    }, 3000);
}

// ============================================================================
// DASHBOARD
// ============================================================================

function showDashboard() {
    // Hide login, show dashboard
    elements.loginSection.classList.add('hidden');
    elements.dashboardSection.classList.remove('hidden');
    
    // Update manager name in header
    elements.managerName.textContent = `👤 ${state.managerName}`;
    elements.managerName.classList.remove('hidden');
    elements.logoutBtn.classList.remove('hidden');
    
    // Load dashboard data
    refreshDashboard();
}

async function refreshDashboard() {
    console.log('Refreshing dashboard data...');
    
    // Disable refresh button
    elements.refreshBtn.disabled = true;
    elements.refreshBtn.textContent = '🔄 Refreshing...';
    
    try {
        // Load stats and transactions in parallel
        await Promise.all([
            loadStats(),
            loadTransactions()
        ]);
        
        console.log('Dashboard refreshed successfully');
    } catch (error) {
        console.error('Refresh error:', error);
        alert('Failed to refresh dashboard. Please try again.');
    } finally {
        elements.refreshBtn.disabled = false;
        elements.refreshBtn.textContent = '🔄 Refresh';
    }
}

// ============================================================================
// STATISTICS
// ============================================================================

async function loadStats() {
    try {
        const response = await fetch(`${API_BASE_URL}/api/stats`);
        const stats = await response.json();
        
        state.stats = stats;
        updateStatsDisplay();
    } catch (error) {
        console.error('Error loading stats:', error);
        throw error;
    }
}

function updateStatsDisplay() {
    if (!state.stats) return;
    
    elements.statTotalStudents.textContent = state.stats.total_students;
    elements.statActiveStudents.textContent = state.stats.active_students;
    elements.statTodayApproved.textContent = state.stats.today_approved;
    elements.statTodayDenied.textContent = state.stats.today_denied;
    elements.statTodaySuspicious.textContent = state.stats.today_suspicious;
}

// ============================================================================
// TRANSACTIONS
// ============================================================================

async function loadTransactions() {
    try {
        const response = await fetch(`${API_BASE_URL}/api/transactions/recent?limit=100`);
        const data = await response.json();
        
        state.transactions = data.transactions;
        updateTransactionsDisplay();
    } catch (error) {
        console.error('Error loading transactions:', error);
        throw error;
    }
}

function updateTransactionsDisplay() {
    const filteredTransactions = filterTransactions(state.transactions);
    
    // Update count
    elements.transactionCount.textContent = `Total: ${filteredTransactions.length} transactions`;
    
    // Clear table
    elements.transactionsTbody.innerHTML = '';
    
    if (filteredTransactions.length === 0) {
        elements.transactionsTbody.innerHTML = `
            <tr>
                <td colspan="8" class="loading">No transactions found</td>
            </tr>
        `;
        return;
    }
    
    // Populate table
    filteredTransactions.forEach(transaction => {
        const row = createTransactionRow(transaction);
        elements.transactionsTbody.appendChild(row);
    });
}

function filterTransactions(transactions) {
    if (state.currentFilter === 'all') {
        return transactions;
    } else if (state.currentFilter === 'approved') {
        return transactions.filter(t => t.decision === 'APPROVED');
    } else if (state.currentFilter === 'denied') {
        return transactions.filter(t => t.decision === 'DENIED');
    }
    return transactions;
}

function createTransactionRow(transaction) {
    const row = document.createElement('tr');
    
    // Format timestamp
    const date = new Date(transaction.timestamp);
    const timeStr = date.toLocaleTimeString('en-US', { 
        hour: '2-digit', 
        minute: '2-digit',
        hour12: true 
    });
    const dateStr = date.toLocaleDateString('en-US', { 
        month: 'short', 
        day: 'numeric' 
    });
    
    // Decision badge
    const badgeClass = transaction.decision === 'APPROVED' ? 'badge-approved' : 'badge-denied';
    
    row.innerHTML = `
        <td>
            <div>${timeStr}</div>
            <small style="color: #95a5a6;">${dateStr}</small>
        </td>
        <td><strong>${transaction.student_id || 'N/A'}</strong></td>
        <td>${transaction.student_name || 'Unknown'}</td>
        <td>${formatMealSlot(transaction.meal_slot)}</td>
        <td><span class="badge ${badgeClass}">${transaction.decision}</span></td>
        <td><small>${transaction.reason}</small></td>
        <td style="text-align: center;">${transaction.factors_matched}/3</td>
        <td style="text-align: center;">${transaction.remaining_tokens !== null ? transaction.remaining_tokens : '-'}</td>
    `;
    
    return row;
}

function formatMealSlot(mealSlot) {
    if (!mealSlot) return '-';
    return mealSlot.charAt(0).toUpperCase() + mealSlot.slice(1);
}

// ============================================================================
// FILTERS
// ============================================================================

function setFilter(filter) {
    state.currentFilter = filter;
    
    // Update button styles
    elements.filterAll.classList.remove('active');
    elements.filterApproved.classList.remove('active');
    elements.filterDenied.classList.remove('active');
    
    if (filter === 'all') {
        elements.filterAll.classList.add('active');
    } else if (filter === 'approved') {
        elements.filterApproved.classList.add('active');
    } else if (filter === 'denied') {
        elements.filterDenied.classList.add('active');
    }
    
    // Refresh display
    updateTransactionsDisplay();
}

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

function updateClock() {
    const now = new Date();
    const timeStr = now.toLocaleTimeString('en-US', {
        hour: '2-digit',
        minute: '2-digit',
        second: '2-digit',
        hour12: true
    });
    const dateStr = now.toLocaleDateString('en-US', {
        weekday: 'short',
        month: 'short',
        day: 'numeric',
        year: 'numeric'
    });
    
    elements.currentTime.textContent = `${dateStr} • ${timeStr}`;
}

// ============================================================================
// START APPLICATION
// ============================================================================

// Initialize when DOM is ready
if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', init);
} else {
    init();
}

