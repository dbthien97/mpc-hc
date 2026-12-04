/*
 * (C) 2003-2006 Gabest
 * (C) 2006-2016 see Authors.txt
 *
 * This file is part of MPC-HC.
 *
 * MPC-HC is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * MPC-HC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "stdafx.h"
#include "mplayerc.h"
#include "GoToDlg.h"
#include "SettingsDefines.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

// CGoToDlg dialog

IMPLEMENT_DYNAMIC(CGoToDlg, CMPCThemeDialog)
CGoToDlg::CGoToDlg(REFERENCE_TIME time, REFERENCE_TIME maxTime, double fps, CWnd* pParent /*=nullptr*/)
    : CMPCThemeDialog(CGoToDlg::IDD, pParent)
    , m_time(time)
    , m_maxTime(maxTime)
    , m_fps(fps)
{
    if (m_fps == 0) {
        CString str = AfxGetApp()->GetProfileString(IDS_R_SETTINGS, IDS_RS_GOTO_FPS, _T("0"));
        float fps2;
        if (_stscanf_s(str, _T("%f"), &fps2) == 1) {
            m_fps = fps2;
        }
    }
}

CGoToDlg::~CGoToDlg()
{
}

void CGoToDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Text(pDX, IDC_EDIT1, m_timestr);
    DDX_Text(pDX, IDC_EDIT2, m_framestr);
    DDX_Control(pDX, IDC_EDIT1, m_timeedit);
    DDX_Control(pDX, IDC_EDIT2, m_frameedit);
    fulfillThemeReqs();
}

BOOL CGoToDlg::OnInitDialog()
{
    __super::OnInitDialog();

    bool showHours = (m_maxTime >= 3600 * 1000 * 10000i64);

    if (showHours) {
        m_timeedit.EnableMask(_T("DD DD DD DDD"), _T("__:__:__.___"), L'0', _T("0123456789"));
    } else {
        m_timeedit.EnableMask(_T("DD DD DDD"), _T("__:__.___"), L'0', _T("0123456789"));
    }
    m_timeedit.EnableGetMaskedCharsOnly(false);
    m_timeedit.EnableSelectByGroup(false);

    int time = (int)(m_time / 10000);
    if (time >= 0) {
        if (showHours) {
            m_timestr.Format(_T("%02d:%02d:%02d.%03d"),
                             (time / (1000 * 60 * 60)) % 60,
                             (time / (1000 * 60)) % 60,
                             (time / 1000) % 60, time % 1000);
        } else {
            m_timestr.Format(_T("%02d:%02d.%03d"),
                             (time / (1000 * 60)) % 60,
                             (time / 1000) % 60,
                             time % 1000);
        }

        if (m_fps > 0) {
            m_framestr.Format(_T("%d, %.3f"), (int)(m_fps * m_time / 10000000 + 1.5), m_fps);
        }

        UpdateData(FALSE);

        switch (AfxGetApp()->GetProfileInt(IDS_R_SETTINGS, IDS_RS_GOTO_LAST_USED, TYPE_TIME)) {
            default:
            case TYPE_TIME:
                m_timeedit.SetFocus();
                m_timeedit.SetSel(0, 0);
                break;
            case TYPE_FRAME:
                m_frameedit.SetFocus();
                m_frameedit.SetSel(0, m_framestr.Find(','));
                break;
        }

    }

    return FALSE;

    //  return TRUE;  // return TRUE unless you set the focus to a control
    // EXCEPTION: OCX Property Pages should return FALSE
}


BEGIN_MESSAGE_MAP(CGoToDlg, CMPCThemeDialog)
    ON_BN_CLICKED(IDC_OK1, OnParseTimeCode)
    ON_BN_CLICKED(IDC_OK2, OnParseFrameCode)
END_MESSAGE_MAP()


// CGoToDlg message handlers

void CGoToDlg::OnParseTimeCode()
{
    UpdateData();

    AfxGetApp()->WriteProfileInt(IDS_R_SETTINGS, IDS_RS_GOTO_LAST_USED, TYPE_TIME);

    unsigned int hh = 0;
    unsigned int mm = 0;
    float ss = 0.0f;
    WCHAR c; // extra character to ensure the end of string was reached

    if (((swscanf_s(m_timestr, L"%f%c", &ss, &c, 1) == 1) // ss[.ms]
            || (swscanf_s(m_timestr, L"%u:%f%c", &mm, &ss, &c, 1) == 2 && ss < 60.0f) // mm:ss[.ms]
            || (swscanf_s(m_timestr, L"%u:%u:%f%c", &hh, &mm, &ss, &c, 1) == 3 && mm < 60  && ss < 60.0f)) // hh:mm:ss[.ms]
            && ss >= 0.0f) {

        int time = (int)(1000.0f * ((hh * 60 + mm) * 60 + ss) + 0.5f);
        m_time = time * 10000i64;

        OnOK();
    } else {
        AfxMessageBox(IDS_GOTO_ERROR_PARSING_TIME, MB_ICONEXCLAMATION | MB_OK, 0);
    }
}

void CGoToDlg::OnParseFrameCode()
{
    UpdateData();

    AfxGetApp()->WriteProfileInt(IDS_R_SETTINGS, IDS_RS_GOTO_LAST_USED, TYPE_FRAME);

    int frame;
    float fps;
    WCHAR c1; // delimiter character
    WCHAR c2; // extra character to ensure the end of string was reached

    int result = swscanf_s(m_framestr, L"%d%c%f%c", &frame, &c1, 1, &fps, &c2, 1);
    if (result == 1) {
        m_time = frame < 2 ? 0LL : (REFERENCE_TIME)ceil(10000000.0 * (frame - 1) / m_fps);
        OnOK();
    } else if (result == 3 && c1 == L',') {
        m_time = frame < 2 ? 0LL : (REFERENCE_TIME)ceil(10000000.0 * (frame - 1) / fps);
        OnOK();
    } else if (result == 0 || c1 != L',') {
        AfxMessageBox(IDS_GOTO_ERROR_PARSING_TEXT, MB_ICONEXCLAMATION | MB_OK, 0);
    } else {
        AfxMessageBox(IDS_GOTO_ERROR_PARSING_FPS, MB_ICONEXCLAMATION | MB_OK, 0);
    }
}

void CGoToDlg::OnOK()
{
    if (m_time > m_maxTime) {
        AfxMessageBox(IDS_GOTO_ERROR_INVALID_TIME, MB_ICONEXCLAMATION | MB_OK, 0);
    } else {
        __super::OnOK();
    }
}

BOOL CGoToDlg::PreTranslateMessage(MSG* pMsg)
{
    if (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_RETURN) {
        if (*GetFocus() == m_timeedit) {
            OnParseTimeCode();
        } else if (*GetFocus() == m_frameedit) {
            OnParseFrameCode();
        }

        return TRUE;
    }

    return __super::PreTranslateMessage(pMsg);
}

CGoToFileDlg::CGoToFileDlg(std::function<bool(unsigned int)> onGo, CWnd* pParent)
    : CMPCThemeDialog(IDD, pParent)
    , m_onGo(std::move(onGo))
{
}

BEGIN_MESSAGE_MAP(CGoToFileDlg, CMPCThemeDialog)
    ON_WM_DESTROY()
END_MESSAGE_MAP()

BOOL CGoToFileDlg::OnInitDialog()
{
    __super::OnInitDialog();
    CRect rect;
    GetWindowRect(rect);
    const int unset = (std::numeric_limits<int>::min)();
    int x = static_cast<int>(AfxGetApp()->GetProfileInt(IDS_R_SETTINGS, IDS_RS_GOTO_FILE_X, unset));
    int y = static_cast<int>(AfxGetApp()->GetProfileInt(IDS_R_SETTINGS, IDS_RS_GOTO_FILE_Y, unset));
    if (x != unset && y != unset) {
        CRect saved(CPoint(x, y), rect.Size());
        HMONITOR monitor = MonitorFromRect(saved, MONITOR_DEFAULTTONEAREST);
        MONITORINFO info = { sizeof(info) };
        if (monitor && GetMonitorInfo(monitor, &info)) {
            x = (std::max)(info.rcWork.left, (std::min)(static_cast<LONG>(x), info.rcWork.right - rect.Width()));
            y = (std::max)(info.rcWork.top, (std::min)(static_cast<LONG>(y), info.rcWork.bottom - rect.Height()));
            SetWindowPos(nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
    }
    GetDlgItem(IDC_GOTOFILE_INDEX)->SetFocus();
    return FALSE;
}

void CGoToFileDlg::OnDestroy()
{
    CRect rect;
    GetWindowRect(rect);
    AfxGetApp()->WriteProfileInt(IDS_R_SETTINGS, IDS_RS_GOTO_FILE_X, rect.left);
    AfxGetApp()->WriteProfileInt(IDS_R_SETTINGS, IDS_RS_GOTO_FILE_Y, rect.top);
    __super::OnDestroy();
}

void CGoToFileDlg::OnCancel()
{
    DestroyWindow();
}

BOOL CGoToFileDlg::PreTranslateMessage(MSG* pMsg)
{
    if (pMsg->message == WM_KEYDOWN || pMsg->message == WM_SYSKEYDOWN) {
        BYTE modifiers = 0;
        modifiers |= GetKeyState(VK_CONTROL) < 0 ? FCONTROL : 0;
        modifiers |= GetKeyState(VK_SHIFT) < 0 ? FSHIFT : 0;
        modifiers |= GetKeyState(VK_MENU) < 0 ? FALT : 0;

        const CAppSettings& settings = AfxGetAppSettings();
        for (POSITION pos = settings.wmcmds.GetHeadPosition(); pos;) {
            const wmcmd& command = settings.wmcmds.GetNext(pos);
            if (command.cmd == ID_PLAYLIST_GOTO_FILE && command.key == pMsg->wParam
                    && (command.fVirt & (FCONTROL | FSHIFT | FALT)) == modifiers) {
                GetParent()->PostMessage(WM_COMMAND, ID_PLAYLIST_GOTO_FILE);
                return TRUE;
            }
        }
    }
    return __super::PreTranslateMessage(pMsg);
}

void CGoToFileDlg::OnOK()
{
    if (m_navigationPending) {
        return;
    }

    CString text;
    GetDlgItemText(IDC_GOTOFILE_INDEX, text);
    if (text.IsEmpty()) {
        return;
    }

    unsigned int index = 0;
    for (int i = 0; i < text.GetLength(); ++i) {
        const auto digitChar = text[i];
        if (digitChar < _T('0') || digitChar > _T('9')) {
            return;
        }
        const unsigned int digit = digitChar - _T('0');
        const unsigned int maximum = std::numeric_limits<unsigned int>::max();
        index = index > (maximum - digit) / 10 ? maximum : index * 10 + digit;
    }

    m_navigationPending = true;
    GetDlgItem(IDC_GOTOFILE_INDEX)->EnableWindow(FALSE);
    GetDlgItem(IDOK)->EnableWindow(FALSE);
    if (!m_onGo(index)) {
        FinishNavigation(false);
    }
}

void CGoToFileDlg::FinishNavigation(bool success)
{
    if (!m_navigationPending || !GetSafeHwnd()) {
        return;
    }

    m_navigationPending = false;
    if (success) {
        SetDlgItemText(IDC_GOTOFILE_INDEX, _T(""));
    }
    GetDlgItem(IDC_GOTOFILE_INDEX)->EnableWindow(TRUE);
    GetDlgItem(IDOK)->EnableWindow(TRUE);
    GetDlgItem(IDC_GOTOFILE_INDEX)->SetFocus();
}
