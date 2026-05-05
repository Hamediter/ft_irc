*This project has been created as part of the 42 curriculum by mbenzira and aboutale.*



# ft_irc



## 📖 Introduction
Welcome to **ft_irc**, a lightweight and efficient IRC (Internet Relay Chat) server written in C++98. The goal of this document is to introduce you to the key concepts of the IRC protocol, the server's internal workings, and the various methods for using and testing it.

## 📜 What is the IRC standard?
IRC is a client-server communication protocol, originally created in 1988 to enable instant messaging over a network. Its rules have been standardized through various RFCs (Request For Comments), primarily **RFC 1459** and later the **RFC 2812** series.

IRC is characterized by:

- **A pure ASCII text format:** The client communicates with the server by sending standard text lines in the form of commands (e.g., `JOIN #chat`, `PRIVMSG Alice: Hi!`). Server responses and events are sent in the same format.

- **A network structure:** Although this program implements a standalone server, the IRC philosophy is designed to be distributed. Clients connect to the server, which certifies the network status and relays messages.

- **Chains:** Preceded by a `#` or `&` (e.g., `#general`), these are broadcast spaces where a user's messages are distributed to all other users in the channel.

The standard describes, on the one hand, the strict syntax of commands, the management of privileges via modes (`+i` for invite-only, `+o` for channel operator, etc.), and the server's numerical response codes (such as `401 ERR_NOSUCHNICK` if a user does not exist).

## 🔌 Socket and Multiplexing Operation
To establish continuous and asynchronous TCP communication, this server relies on system management of **sockets**.

The basic principle follows these steps:

1. **`socket()`**: Creates a communication point (file descriptor) for the server.

2. **`bind()`**: Attaches the socket to the machine's IP address and the monitored port (e.g., 6667).

3. **`listen()`**: Declares the server's availability to receive connections.

4. **Multiplexing (`poll()`)**: This server uses a single-threaded architecture based on asynchronous multiplexing for optimization and simplicity (avoiding the overhead associated with multithreading/forking). A single loop continuously queries the system via `poll()` to determine **"which of all connected sockets has text available to read, or the ability to write"**.

5. **`accept()`**: When a new user attempts to connect, `poll` signals the main event. Via `accept()`, a **new, unique "client" socket** is generated, dedicated exclusively to that user's dialogue.

6. **`recv()` and `send()`**: The server loops through these input/output requests in a non-blocking manner to fill the buffers of the corresponding clients, processing the data on the fly.

## 🏗️ Code Architecture and Functioning
The code architecture was logically constructed to separate responsibilities.

- **`Server`** (`src/Server.cpp`)

This is the main controller. This is where the main listening socket and the `poll` loop are located. It continuously monitors for events. If it receives a new connection, it instantiates a new _Client_ object. If it receives data, it fills the buffer of the relevant client. Once a complete network line (`\r\n`) has been read, the server passes the command to the parser. The `Server` also stores complete lists of users and channels, forming the server's global "memory."

- **`Client`** (`src/Client.cpp`)
This entity represents the physical user connected on the other side of the screen (with their FD/connection socket). This class stores their nickname, personal identifiers, and authentication status (for example, whether they have successfully entered their network password or set their NICK). It also incorporates two data buffers: one to concatenate the messages received from the client bit by bit, and the other to queue the messages the server will attempt to respond to later.

- **`Channel`** (`src/Channel.cpp`)
This is a group of clients. When a client types `JOIN #team`, a _Channel_ object responsible for the chat room is either retrieved (if it already exists) or instantiated. A `Channel` stores the list of all its participants, the identity of the creator and/or administrators (channel operators), the current topic, and individually configures its validation modes (requires a password `+k`, invites only `+i`, operator mode). Most importantly, this component allows the server to forward a single client's message to all other clients registered in the channel.



Command (src/Command.cpp)
This is the IRC text parsing system. Every time a client sends a valid character string via TCP (a complete IRC command), Command translates the text. It extracts the verb (e.g., PRIVMSG), checks that the syntax and number of arguments are respected, and then triggers the necessary routines. This structure handles all the business logic, controls protocol constraints and rules, and returns error codes if there are failures.

- **`Command`** (`src/Command.cpp`)

This is IRC's text parsing system. Whenever a client sends a valid string (a complete IRC command) via TCP, `Command` translates the text. It extracts the verb (e.g., `PRIVMSG`), verifies that the syntax and number of arguments are correct, and then triggers the necessary routines. This structure manages all the business logic, controls the protocol constraints and rules, and returns error codes if any failures occur.

---

## 🚀 Usage: How the program works

### 1. Compilation
To compile the project, simply use the `Makefile` provided in the repository root:
```bash
make
```

### 2. Launching the server
The server requires two mandatory arguments: the port on which to listen and the network password that clients must provide.
```bash
./ircserv <port> <password>
```
- `<port>`: The listening port (for example: `6667`, traditionally used for IRC).

- `<password>`: The password required to connect to the network.

### 3. Internal operation
Once launched, the server will initialize its main socket on the requested port and enter an infinite loop with `poll()`. It listens continuously without unnecessarily consuming CPU. If it receives a connection, it accepts it; If it receives a message, it reads the data buffer and executes the corresponding command.

## 🧪 Testing and Using the Server

To verify that the server is working correctly, you have two main methods: using the command line via `netcat` or with a real IRC client.

### Method 1: Direct Interaction with Netcat (nc)
Ideal for analyzing the server's exact responses and parsing your commands (the standard delimiter in IRC is `\r\n` (CRLF)).

Open a terminal and connect to the server:
```bash
nc 127.0.0.1 6667
```

*Recommended raw connection sequence (to be typed sequentially):*
```irc
PASS your_password
NICK tester
USER tester 0 * :Tester Real Nickname
```

The welcome message (RPL_WELCOME, number `001`) sent by the server will confirm that you are successfully authenticated and registered.

### Method 2: Using an IRC Client (e.g., Irssi, WeeChat)
IRC clients greatly simplify communication by formatting the terminal interface (or GUI).

Example with **Irssi** (Terminal):

1. Launch Irssi: `irssi`
2. Connect to the local server using the port and network password:
```irc
/connect localhost 6667 password

```

Example with **WeeChat** (Terminal):

1. Launch WeeChat: `weechat`
2. Add the server and connect to it:
```irc
/server add myirc 127.0.0.1/6667 -password=password

/connect myirc

### 📋 Main Supported IRC Commands

Here is an overview of the main features implemented by the server, categorized by area of ​​operation:

#### 1. Establishing and Maintaining a Connection:

- `PASS <password>`: Specifies the server's network password.
- `NICK <nickname>`: Choose ("save") or change your nickname.
- `USER <user> <mode> <unused> :<realname>`: Specify your final username.
- `PING <token>`: Sends a network test to the server. The program responds with `PONG <token>`.
- `QUIT [reason]`: Voluntarily disconnects. The server notifies other interested users.

#### 2. Messaging:

- `PRIVMSG <target>:<message>`: Send a text message to a specific user or an entire channel (e.g., `/msg username Hello`).

- `NOTICE <target>:<message>`: Similar to PRIVMSG, but by default, no automatic error message is generated (primarily used by and for bots).

#### 3. Channels:

- `JOIN <#channel> [password]`: Join a channel. If it doesn't exist, it will be automatically created (and you will become an operator).

- `LEAVE <#channel> [reason]`: Leave a channel (e.g., `/part #general Bye!`).

- `TOPIC <#channel> [subject]`: View or publicly set the topic of a channel.

- `KICK <#channel> <user> [reason]`: Forcefully remove a user. This command requires elevated privileges (operator `+o`).

- `INVITE <user> <#channel>`: (Operator required) Invite a member to a channel locked using mode `+i`.

#### 4. Managing a channel via `MODE`:
- `MODE <#channel> +i` / `-i`: Make the channel accessible only upon invitation confirmation.

- `MODE <#channel> +t` / `-t`: Restrict the ability to change the channel topic to operators only.

- `MODE <#channel> +k <password>` / `-k`: Restrict channel access with a mandatory password.

- `MODE <#channel> +o <username>` / `-o <username>`: Grant or remove operator status for a specified user in the channel.

- `MODE <#channel> +l <number_limit>` / `-l`: Cap the maximum number of participants in the channel.

## 🤖 The "Bobot" Bot
The server includes a virtual bot named **Bobot**. It doesn't need to log in like a real client and natively listens for server events:

- **Automatic Moderation:** Bobot silently monitors all messages sent in the chat channels. If it detects a prohibited word (insults, etc.), the offending message is blocked and the user is instantly removed from the channel.

- **Interactive Commands:** It is possible to interact with the bot via commands (`/msg Bobot <command>` or directly within a channel).

- `!time`: Retrieves and displays the current local time of the server.

- `!joke`: Tells a randomly chosen geek joke (available via private message with the bot).

## 📁 File Transfer (DCC)
The server is capable of initiating peer-to-peer file transfers thanks to support for the **DCC (Direct Client-to-Client)** protocol.

- **Sending:** `DCC SEND <username> <file> <ip> <port> <size>`: When a client attempts to send a file, the server intercepts the arguments and neatly encapsulates them in a CTCP (Client-To-Client Protocol) message. This formatted offer (`\001DCC SEND...\001`) is then relayed directly to the target via `PRIVMSG`. Clients can then authenticate to it live (P2P) outside the IRC server's network.

- **Receiving:** On the receiving end, if you are using a full IRC client (such as Irssi, WeeChat, or HexChat), the software automatically interprets this request. To retrieve the file, you generally just need to use your client's accept command (for example, `/dcc get <sender_username>` or `/dcc accept`). The download will then take place directly from computer to computer.