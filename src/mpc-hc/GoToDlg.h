/*
 * (C) 2003-2006 Gabest
 * (C) 2006-2013 see Authors.txt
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

#pragma once

#include <afxwin.h>
#include <afxmaskededit.h>
#include "resource.h"
#include "CMPCThemeDialog.h"
#include "CMPCThemeEdit.h"
#include "CMPCThemeMaskedEdit.h"
#include <functional>


// CGoToDlg dialog

class CGoToDlg : public CMPCThemeDialog
{
    DECLARE_DYNAMIC(CGoToDlg)

    enum { TYPE_TIME, TYPE_FRAME };

public:
    CGoToDlg(REFERENCE_TIME time = -1, REFERENCE_TIME maxTime = -1, double fps = 0, CWnd* pParent = nullptr);   // standard constructor
    virtual ~CGoToDlg();

    CString m_timestr;
    CString m_framestr;
    CMPCThemeMaskedEdit m_timeedit;
    CMPCThemeEdit m_frameedit;

    REFERENCE_TIME m_time;
    REFERENCE_TIME m_maxTime;
    double m_fps;

    // Dialog Data
    enum { IDD = IDD_GOTO_DLG };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    virtual BOOL OnInitDialog();
    virtual BOOL PreTranslateMessage(MSG* pMsg);

    DECLARE_MESSAGE_MAP()

public:
    afx_msg void OnParseTimeCode();
    afx_msg void OnParseFrameCode();
    virtual void OnOK();
};

// Jumps to a one-based position in the current playlist without closing the dialog.
class CGoToFileDlg : public CMPCThemeDialog
{
public:
    explicit CGoToFileDlg(std::function<bool(unsigned int)> onGo, CWnd* pParent = nullptr);
    void FinishNavigation(bool success);
    bool IsNavigationPending() const { return m_navigationPending; }

    enum { IDD = IDD_GOTO_FILE_DLG };

protected:
    BOOL OnInitDialog() override;
    void OnOK() override;
    void OnCancel() override;
    BOOL PreTranslateMessage(MSG* pMsg) override;
    afx_msg void OnDestroy();
    DECLARE_MESSAGE_MAP()

private:
    std::function<bool(unsigned int)> m_onGo;
    bool m_navigationPending = false;
};
