# P2P File Sharing System

A complete BitTorrent-style peer-to-peer file sharing system with a C++ backend and innovative web frontend featuring visual flowcharts that guide users through the complex P2P operations.

## 🚀 Key Features

### Technical Core
- **BitTorrent-style P2P Protocol**: Piece-wise file transfers with SHA1 integrity checking
- **C++ Backend**: High-performance tracker server and peer clients
- **User Management**: Account creation, authentication, and session management
- **Group-based Sharing**: Users can create and join sharing groups
- **Multi-threaded Architecture**: Concurrent file transfers and peer connections

### Key Innovation - Visual Web Interface
- **Interactive Flowcharts**: Visual step-by-step guide for P2P operations
- **Real-time Progress Tracking**: Live updates on file transfers and peer connections
- **Command Automation**: One-click execution of complex P2P commands
- **Peer Visualization**: See connected peers and their file availability
- **WebSocket Integration**: Real-time communication between frontend and backend

## 🏗️ Architecture

```
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   Web Frontend  │    │  Tracker Server │    │  Peer Clients   │
│                 │    │                 │    │                 │
│ • Flowcharts    │◄──►│ • User Manager  │◄──►│ • Download Mgr  │
│ • Progress UI   │    │ • Group Manager │    │ • Upload Mgr    │
│ • Command Panel │    │ • File Tracker  │    │ • Piece Mgr     │
│ • Real-time     │    │ • WebSocket API │    │ • Peer Server   │
└─────────────────┘    └─────────────────┘    └─────────────────┘
```

## 📁 Project Structure

```
p2p-file-sharing/
├── common/                 # Shared libraries
│   ├── src/
│   │   ├── common.h/cpp    # Core data structures
│   │   ├── protocol.h/cpp  # Message protocols
│   │   ├── file_utils.h/cpp # File operations
│   │   ├── network_utils.h/cpp # Network utilities
│   │   └── sha1.h/cpp      # SHA1 hashing
├── tracker/                # Tracker server
│   ├── src/
│   │   ├── main.cpp        # Entry point
│   │   ├── tracker.h/cpp   # Main tracker class
│   │   ├── user_manager.h/cpp # User management
│   │   ├── group_manager.h/cpp # Group management
│   │   └── file_tracker.h/cpp # File tracking
├── client/                 # Peer client
│   ├── src/
│   │   ├── main.cpp        # Entry point
│   │   ├── client.h/cpp    # Main client class
│   │   ├── download_manager.h/cpp # Download handling
│   │   ├── upload_manager.h/cpp # Upload handling
│   │   ├── piece_manager.h/cpp # Piece management
│   │   └── peer_server.h/cpp # Peer server
├── web-frontend/           # Web interface
│   ├── index.html          # Main page
│   ├── assets/
│   │   ├── css/            # Styling
│   │   └── js/             # JavaScript modules
│   └── api/                # WebSocket server
├── config/                 # Configuration files
├── scripts/                # Build and run scripts
└── docs/                   # Documentation
```

## 🛠️ Installation

### Prerequisites
- C++17 compatible compiler (GCC 7+ or Clang 5+)
- Make
- Node.js and npm (for web frontend)
- OpenSSL development libraries

### Quick Start

1. **Clone the repository**
   ```bash
   git clone <repository-url>
   cd p2p-file-sharing
   ```

2. **Build the system**
   ```bash
   make all
   # or
   ./build.sh
   ```

3. **Start the system**
   ```bash
   ./run_system.sh
   ```

4. **Access the web interface**
   Open your browser to `http://localhost:3000`

### Manual Build

```bash
# Build all components
make all

# Build specific components
make -C tracker
make -C client

# Clean build
make clean && make all
```

## 🚀 Usage

### Starting the System

1. **Start Tracker Server**
   ```bash
   ./bin/tracker 8080
   ```

2. **Start Web Interface**
   ```bash
   cd web-frontend
   npm start
   ```

3. **Access Web Interface**
   Open `http://localhost:3000` in your browser

### Using the Visual Interface

1. **Follow the Flowchart**: The web interface shows a visual flowchart with steps to set up your P2P client
2. **Click Steps**: Click on each step in the flowchart to execute the corresponding commands
3. **Monitor Progress**: Watch real-time progress bars and peer connections
4. **Upload/Download**: Use the file operations panel to share and download files

### Command Line Usage

**Start a Client**
```bash
./bin/client -t localhost:8080 -p 9090 -u alice -w password123
```

**Create a Group**
```bash
# Through web interface or programmatically
```

**Upload a File**
```bash
# Through web interface - select file and group
```

**Download a File**
```bash
# Through web interface - select file and save location
```

## 🔧 Configuration

### Tracker Configuration (`config/tracker.conf`)
```ini
server.port = 8080
server.max_connections = 100
user.session_timeout = 86400
file.max_file_size = 1073741824
```

### Client Configuration (`config/client.conf`)
```ini
tracker.host = localhost
tracker.port = 8080
peer.port = 9090
download.max_concurrent = 5
```

### Network Configuration (`config/network.conf`)
```ini
network.compression = true
bandwidth.max_upload = 0
security.encrypt_connections = false
```

## 🧪 Testing

```bash
# Run all tests
make test

# Run specific test suites
cd tests
make test-unit
make test-integration
```

## 📊 Monitoring

The system provides comprehensive monitoring through:

- **Web Interface**: Real-time progress tracking and peer visualization
- **Log Files**: Detailed logging in `data/logs/`
- **Metrics**: System performance metrics and statistics
- **Health Checks**: Automatic health monitoring and alerts

## 🔒 Security Features

- **User Authentication**: Secure login and session management
- **File Integrity**: SHA1 checksums for all file pieces
- **Group-based Access**: Controlled file sharing within groups
- **Network Security**: Configurable encryption and SSL support
- **Rate Limiting**: Protection against abuse and DoS attacks

## 🌐 Web Interface Features

### Visual Flowchart
- Step-by-step guidance through P2P setup
- Interactive command execution
- Progress tracking and status updates
- Error handling and recovery suggestions

### Real-time Updates
- Live peer connection status
- File transfer progress bars
- System health monitoring
- Instant notifications and alerts

### File Management
- Drag-and-drop file uploads
- File browser with metadata
- Download queue management
- Transfer history and statistics

## 🚀 Advanced Features

### Performance Optimizations
- Multi-threaded file transfers
- Connection pooling and reuse
- Intelligent piece selection
- Bandwidth management and QoS

### Scalability
- Horizontal scaling support
- Load balancing capabilities
- Distributed tracker architecture
- Efficient memory management

### Extensibility
- Plugin architecture for custom protocols
- API for third-party integrations
- Configurable message handlers
- Custom authentication backends

## 🤝 Contributing

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/amazing-feature`)
3. Commit your changes (`git commit -m 'Add amazing feature'`)
4. Push to the branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request

## 📝 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## 🙏 Acknowledgments

- BitTorrent protocol specification
- Open source P2P libraries and tools
- Web development community for UI/UX inspiration
- Contributors and testers

## 📞 Support

- **Documentation**: Check the `docs/` directory
- **Issues**: Report bugs and feature requests via GitHub Issues
- **Discussions**: Join community discussions
- **Email**: Contact the development team

---

**Built with ❤️ for the P2P community**
