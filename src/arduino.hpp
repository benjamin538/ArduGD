#pragma once
#include <Windows.h>
#include <Geode/Geode.hpp>

using namespace geode::prelude;

/*
static class Arduino to communicate with port
*/
class Arduino {
private:
    inline static HANDLE hComm = INVALID_HANDLE_VALUE;
public:
    /*opens port on `port` saved value if saved value not exists / == 0
    returns TRUE if successfully opened and FALSE if something gone wrong*/
    static bool open(int baudRate) {
        int portNum = Mod::get()->getSavedValue<int>("port");
        if (!portNum || portNum == 0) {
            log::error("cant find port");
            return false;
        }
        const std::string portFile = std::format("\\\\.\\COM{}", portNum); 
        hComm = CreateFileA(portFile.c_str(), GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        if (hComm == INVALID_HANDLE_VALUE) {
            log::error("port not opened");
            return false;
        }
        COMMTIMEOUTS timeouts = {0};
        timeouts.ReadIntervalTimeout = 20;
        timeouts.ReadTotalTimeoutMultiplier = 1;
        timeouts.ReadTotalTimeoutConstant = 50;
        timeouts.WriteTotalTimeoutConstant = 50;
        timeouts.WriteTotalTimeoutMultiplier = 1;
        SetCommTimeouts(hComm, &timeouts);
        DCB dcbStruct = {0};
        dcbStruct.BaudRate = baudRate;
        dcbStruct.StopBits = ONESTOPBIT;
        dcbStruct.DCBlength = sizeof(dcbStruct);
        dcbStruct.fDtrControl = DTR_CONTROL_DISABLE;
        BOOL status = GetCommState(hComm, &dcbStruct);
        if (status == FALSE) {
            log::error("getcommstate failed, closing");
            CloseHandle(hComm);
            return false;
        }
        SetCommState(hComm, &dcbStruct);
        log::info("successfuly opened");
        PurgeComm(hComm, PURGE_RXCLEAR | PURGE_TXCLEAR);
        return true;
    }

    /*overloaded function where YOU specifying the port*/
    static bool open(int port, int baudRate) {
        const std::string portFile = std::format("\\\\.\\COM{}", port); 
        hComm = CreateFileA(portFile.c_str(), GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        if (hComm == INVALID_HANDLE_VALUE) {
            log::error("port not opened");
            return false;
        }
        COMMTIMEOUTS timeouts = {0};
        timeouts.ReadIntervalTimeout = 20;
        timeouts.ReadTotalTimeoutMultiplier = 1;
        timeouts.ReadTotalTimeoutConstant = 50;
        timeouts.WriteTotalTimeoutConstant = 50;
        timeouts.WriteTotalTimeoutMultiplier = 1;
        SetCommTimeouts(hComm, &timeouts);
        DCB dcbStruct = {0};
        dcbStruct.BaudRate = baudRate;
        dcbStruct.ByteSize = 8;
        dcbStruct.Parity = NOPARITY;
        dcbStruct.StopBits = ONESTOPBIT;
        SetCommState(hComm, &dcbStruct);
        BOOL status = GetCommState(hComm, &dcbStruct);
        if (status == FALSE) {
            log::error("getcommstate failed, closing");
            CloseHandle(hComm);
            return false;
        }
        log::info("successfuly opened");
        return true;
    }

    /*closes port if it was opened, if not, just prints the error*/
    static bool close() {
        if (hComm != INVALID_HANDLE_VALUE)  {
            CloseHandle(hComm);
            log::info("closed");
            hComm = INVALID_HANDLE_VALUE;
            return true;
        } else {
            log::error("already closed");
            return false;
        }
    }

    /*prints `str` in port, returns TRUE if successfully printed and FALSE if something gone wrong*/
    static bool write(const char* str) {
        if (hComm != INVALID_HANDLE_VALUE) {
            DWORD bytesWritten = 0;
            BOOL status = WriteFile(hComm, str, strlen(str), &bytesWritten, NULL);
            if (status == TRUE) log::info("written to port"); 
            else log::error("cant write to port for unknown reason");
            return (status == TRUE) ? true : false;
        } else {
            log::error("cant write to non opened port");
            return false;
        }
    }

    /*returns TRUE if opened, FALSE if not*/
    static bool isOpened() {
        return hComm != INVALID_HANDLE_VALUE;
    }
    
    /*reads port and returns bytes
    max size of buffer is 1024 bytes, you cant complain about it*/
    static std::string read() {
        if (hComm != INVALID_HANDLE_VALUE) {
            DWORD bytesRead;
            char buff[1024] = {0};
            BOOL success = ReadFile(hComm, buff, sizeof(buff), &bytesRead, NULL);
            if (bytesRead > 0) {
                log::info("got bytes");
                return std::string(buff);
            }
        } else {
            log::error("cant read non opened port");
            return "";
        }
        return "";
    }
};