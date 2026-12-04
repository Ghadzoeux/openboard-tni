/*
 * Copyright (C) 2015-2022 Département de l'Instruction Publique (DIP-SEM)
 *
 * Copyright (C) 2013 Open Education Foundation
 *
 * Copyright (C) 2010-2013 Groupement d'Intérêt Public pour
 * l'Education Numérique en Afrique (GIP ENA)
 *
 * This file is part of OpenBoard.
 *
 * OpenBoard is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License,
 * with a specific linking exception for the OpenSSL project's
 * "OpenSSL" library (or with modified versions of it that use the
 * same license as the "OpenSSL" library).
 *
 * OpenBoard is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with OpenBoard. If not, see <http://www.gnu.org/licenses/>.
 */

#include "UBCrashHandler.h"

#ifdef Q_OS_WIN

#include <windows.h>
#include <dbghelp.h>
#include <shlobj.h>

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <stdlib.h>

namespace
{
    wchar_t gLogPath[MAX_PATH * 2] = { 0 };
    volatile LONG gAlreadyCrashing = 0;

    void writeTrace(const char* reason, CONTEXT* context)
    {
        // un seul rapport, même si plusieurs gestionnaires se déclenchent en cascade
        if (InterlockedExchange(&gAlreadyCrashing, 1) != 0)
            return;

        FILE* f = _wfopen(gLogPath, L"a");
        if (!f)
            return;

        SYSTEMTIME t;
        GetLocalTime(&t);
        fprintf(f, "==== OpenBoard (openboard-tni) : plantage le %02d/%02d/%04d a %02d:%02d:%02d ====\n",
                t.wDay, t.wMonth, t.wYear, t.wHour, t.wMinute, t.wSecond);
        fprintf(f, "Cause : %s\n\nPile des appels :\n", reason);

        HANDLE process = GetCurrentProcess();
        void* frames[64];
        USHORT count = 0;

        if (context)
        {
            // pile au moment de l'exception processeur
            CONTEXT ctx = *context;
            STACKFRAME64 frame = {};
            frame.AddrPC.Offset = ctx.Rip;    frame.AddrPC.Mode = AddrModeFlat;
            frame.AddrFrame.Offset = ctx.Rbp; frame.AddrFrame.Mode = AddrModeFlat;
            frame.AddrStack.Offset = ctx.Rsp; frame.AddrStack.Mode = AddrModeFlat;
            while (count < 64 && StackWalk64(IMAGE_FILE_MACHINE_AMD64, process, GetCurrentThread(), &frame, &ctx,
                                             NULL, SymFunctionTableAccess64, SymGetModuleBase64, NULL))
            {
                if (frame.AddrPC.Offset == 0)
                    break;
                frames[count++] = (void*)frame.AddrPC.Offset;
            }
        }
        else
        {
            count = CaptureStackBackTrace(0, 64, frames, NULL);
        }

        char symbolBuffer[sizeof(SYMBOL_INFO) + 512];
        SYMBOL_INFO* symbol = (SYMBOL_INFO*)symbolBuffer;

        for (USHORT i = 0; i < count; i++)
        {
            DWORD64 address = (DWORD64)frames[i];

            char moduleName[MAX_PATH] = "?";
            HMODULE module = NULL;
            if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                   (LPCSTR)address, &module) && module)
            {
                char full[MAX_PATH];
                if (GetModuleFileNameA(module, full, MAX_PATH))
                {
                    const char* base = strrchr(full, '\\');
                    strncpy(moduleName, base ? base + 1 : full, MAX_PATH - 1);
                }
            }

            memset(symbolBuffer, 0, sizeof(symbolBuffer));
            symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
            symbol->MaxNameLen = 511;
            DWORD64 displacement = 0;

            IMAGEHLP_LINE64 line = {};
            line.SizeOfStruct = sizeof(line);
            DWORD lineDisplacement = 0;

            if (SymFromAddr(process, address, &displacement, symbol))
            {
                if (SymGetLineFromAddr64(process, address, &lineDisplacement, &line))
                    fprintf(f, "  %2d  %s!%s  (%s:%lu)\n", i, moduleName, symbol->Name, line.FileName, line.LineNumber);
                else
                    fprintf(f, "  %2d  %s!%s +0x%llx\n", i, moduleName, symbol->Name, (unsigned long long)displacement);
            }
            else
            {
                fprintf(f, "  %2d  %s +0x%llx\n", i, moduleName,
                        (unsigned long long)(module ? address - (DWORD64)module : address));
            }
        }

        fprintf(f, "\n");
        fclose(f);
    }

    [[noreturn]] void finish(const char* reason, CONTEXT* context = NULL)
    {
        writeTrace(reason, context);
        TerminateProcess(GetCurrentProcess(), 3);
        _exit(3);
    }

    LONG WINAPI onUnhandledException(EXCEPTION_POINTERS* info)
    {
        char reason[128];
        sprintf(reason, "exception processeur 0x%08lX", info && info->ExceptionRecord ? info->ExceptionRecord->ExceptionCode : 0UL);
        writeTrace(reason, info ? info->ContextRecord : NULL);
        return EXCEPTION_CONTINUE_SEARCH;
    }

    void onAbort(int)                 { finish("abort() (arret demande par le programme)"); }
    void onTerminate()                { finish("std::terminate (erreur C++ non geree)"); }
    void onPureCall()                 { finish("appel de fonction virtuelle pure (objet en cours de destruction)"); }
    void onInvalidParameter(const wchar_t*, const wchar_t*, const wchar_t*, unsigned int, uintptr_t)
                                      { finish("parametre invalide passe a la bibliotheque C"); }
}

void UBCrashHandler::install()
{
    wchar_t desktop[MAX_PATH] = { 0 };
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_DESKTOPDIRECTORY, NULL, 0, desktop)))
        _snwprintf(gLogPath, MAX_PATH * 2 - 1, L"%s\\OpenBoard-plantage.txt", desktop);
    else
        _snwprintf(gLogPath, MAX_PATH * 2 - 1, L"OpenBoard-plantage.txt");

    // symboles : le fichier OpenBoard.pdb est cherché à côté de l'exécutable
    SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
    SymInitialize(GetCurrentProcess(), NULL, TRUE);

    SetUnhandledExceptionFilter(onUnhandledException);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    signal(SIGABRT, onAbort);
    std::set_terminate(onTerminate);
    _set_purecall_handler(onPureCall);
    _set_invalid_parameter_handler(onInvalidParameter);
}

#else

void UBCrashHandler::install()
{
    // NOOP hors Windows
}

#endif
