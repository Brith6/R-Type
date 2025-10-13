---
layout: home
hero:
  name: R-TYPE
  text: EPITECH PROJECT DOCUMENTATION
  tagline: Advanced C++ Knowledge Unit - Network Game Development
  actions:
    - theme: brand
      text: Get Started
      link: /R-type_Part1/
    - theme: alt
      text: View on GitHub
      link: https://github.com/TekBot-Robotics-Challenge

features:
  - title: Game Engine
    details: Custom ECS (Entity-Component-System) architecture for efficient game development
  - title: Network Architecture
    details: Client-Server architecture supporting 1-4 players with real-time communication
  - title: Build System
    details: Cross-platform build system using CMake and Conan package manager
---

# R-TYPE Project Overview

For this Advanced C++ Knowledge Unit project, R-Type will present the development of network video games. Implementation of a multi-threaded server and a graphical client, using a reusable game engine of our own design. The game should also be fun to play! The purpose of this project is to create a one-to-four player game, using a client/server architecture. This is important. It MUST be a client/server architecture. Peer-to-peer communication is not allowed.

## Installation

### Linux:

```sh
conan install . --build=missing && cmake . -G "Unix Makefiles" && cmake --build .
```

### Windows:

Launch with Visual Studio
cmake

## Usage Example

Products to be delivered: `r-type_server` `r-type_client`

### In Terminal

```sh
./r-type_server [PORT]
```

In another terminal:

```sh
./r-type_client
```

## Constraints

- Cross-platform (CMake Linux & CMake Windows)
- Build: CMake cf.CMake
- Dependencies: Conan cf.Conan
- Protocol: cf.Protocol
- Library: SFML Library cf.SFML

## Controller

| Button      | Direction |
|-------------|-----------|
| Arrow Up    | Top       |
| Arrow Down  | Down      |
| Arrow Left  | Left      |
| Arrow Right | Right     |
| Space       | Shoot     |

## Norme Commit

Git is a fast, scalable, distributed revision control system with an unusually rich command set that provides both high-level operations and full access to internals.

In order to keep things organized, here is the commit style we should try to respect. Doing so will not only clarify the changes we made with each commit, but also increase our capacity to summarize those changes.

- Commits have to be in english.
- Each commit should start with a square bracket enclosed key to declare the reason of the commit. Those keys can be found among those :
	- [ADD] -- if you add files, features, and so on
	- [FIX] -- if you were working on a bug or any form of default that you corrected
	- [DEL] -- if you removed files, features, assets, and so on
	- [UP] -- if you change something without adding any features or content
- Each commit should then be followed by a single line (around 50 characters) explaining basics of the changes. For instance, you can have messages such as "[ADD] Collision system".

## UML
cf.UML

## Game Engine
RTYPE-Game-Engine

## Client
RTYPE-Client

## Server
RTYPE-Server

## Auteurs

- Lal Joncoux-Aydin alias @LalJoncoux-Aydin
- Zoé Lenglemetz alias @zoleng
- Camille Sayous alias @CamilleSA
