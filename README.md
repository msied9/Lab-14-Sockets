# Lab 14: Networking Banking Application

Name: Mia Siedentopf
Course: CPE-2600 Systems Programming, Fall 2026
Section: 121

## Overview

A client/server banking program using TCP sockets. The client asks for an
account number and a command (withdraw, deposit, balance, exit) and sends it
to the server. The server does the transaction, replies with the result and
new balance, and writes each deposit and withdrawal to `transactions.log`.
Both programs end when the client enters `exit`.

## Build and run

    make
    ./Server

In a second terminal:

    ./Client