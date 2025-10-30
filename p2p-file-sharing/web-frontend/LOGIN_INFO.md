# Admin Login Information

## Access Flow

1. **Entry Point**: `index.html` → Redirects to `login.html`
2. **Login Page**: `login.html` → Admin authentication
3. **Home Page**: `home.html` → Main P2P interface (protected)

## Demo Credentials

For testing purposes, use any of these credentials:

| Username | Password  | Role  | Access Level |
|----------|-----------|-------|--------------|
| admin    | admin123  | Admin | **Full system access** + Admin Control Panel |
| user     | user123   | User  | Standard P2P features only |
| demo     | demo123   | User  | Standard P2P features only |

### Admin User Features
When logged in as **admin**, you get:
- 👑 **Admin Badge** in header
- 🛡️ **Admin Control Panel** with full system access
- 📊 **System Statistics** dashboard
- 👥 **View All Users** - Manage all user accounts
- 📁 **View All Files** - Access all shared files
- 📋 **System Logs** - Monitor all activities
- 🔧 **System Settings** - Configure everything
- 📈 **Network Statistics** - Performance monitoring
- 👥 **Manage Groups** - Full group control

## Features

### Login Page (`login.html`)
- Modern, responsive design with gradient background
- Form validation
- "Remember me" functionality
- Demo credentials displayed for easy testing
- Loading animation during authentication
- Error/success alerts
- Auto-redirect after successful login

### Home Page (`home.html`)
- Protected route - redirects to login if not authenticated
- Displays logged-in username in header
- Logout button with confirmation
- Full P2P file sharing functionality
- Session-based authentication

## Session Management

- Uses `sessionStorage` for session data
- Uses `localStorage` for "remember me" feature
- Automatic redirect if not authenticated
- Clean logout with session cleanup

## Security Notes

⚠️ **Important**: This is a demo implementation with client-side authentication.

For production use:
- Implement server-side authentication
- Use secure password hashing (bcrypt, argon2)
- Implement JWT or session tokens
- Add HTTPS/SSL encryption
- Implement rate limiting
- Add CSRF protection
- Use secure cookie storage

## Customization

To add more users, edit the `validCredentials` object in `login.html`:

```javascript
const validCredentials = {
    'admin': 'admin123',
    'user': 'user123',
    'demo': 'demo123',
    'newuser': 'newpassword'  // Add new users here
};
```

## File Structure

```
web-frontend/
├── index.html          # Entry point (redirects to login)
├── login.html          # Admin login page
├── home.html           # Main P2P interface (protected)
├── assets/
│   ├── css/
│   │   └── main.css    # Includes btn-danger style for logout
│   └── js/
│       └── *.js        # Application scripts
└── LOGIN_INFO.md       # This file
```
