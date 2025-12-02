#include "pch.h"
#include "framework.h"
// SHARED_HANDLERS는 미리 보기, 썸네일 및 검색 필터 처리기를 구현하는 ATL 프로젝트에서 정의할 수 있습니다.
#ifndef SHARED_HANDLERS
#include "ShortestDistance.h" // [주의] 본인 프로젝트의 메인 앱 헤더 이름 확인!
#endif

#include "ShortestDistanceDoc.h" // [주의] Doc 헤더가 있다면 포함, 없으면 주석 처리
#include "ShortestDistanceView.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CShortestDistanceView

IMPLEMENT_DYNCREATE(CShortestDistanceView, CView)

BEGIN_MESSAGE_MAP(CShortestDistanceView, CView)
    ON_WM_LBUTTONDOWN()
END_MESSAGE_MAP()

// CShortsetDistanceView 생성/소멸

CShortestDistanceView::CShortestDistanceView() noexcept
{
    m_iFirstSelect = -1;

    // [이미지 로드] 프로젝트 폴더에 파일이 있어야 함
    HRESULT hResult = m_image.Load(_T("koreatech.jpg"));

    if (FAILED(hResult)) {
        // 이미지가 로드되지 않으면 경고창 출력
        AfxMessageBox(_T("이미지를 찾을 수 없습니다!\nkoreatech.jpg 파일이 소스 코드(.cpp)와 같은 폴더에 있는지 확인하세요."));
    }
}

CShortestDistanceView::~CShortestDistanceView()
{
}

BOOL CShortestDistanceView::PreCreateWindow(CREATESTRUCT& cs)
{
    return CView::PreCreateWindow(cs);
}

// [핵심 1] 그리기 함수 (OnDraw 사용)
void CShortestDistanceView::OnDraw(CDC* pDC)
{
    CShortestDistanceDoc* pDoc = GetDocument();
    ASSERT_VALID(pDoc);
    if (!pDoc) return;

    // 더블 버퍼링 (깜빡임 방지)
    CMemDC memDC(*pDC, this);
    CDC* pDrawDC = &memDC.GetDC();

    // 1. 배경 이미지
    if (!m_image.IsNull()) {
        m_image.Draw(pDrawDC->m_hDC, 0, 0);
    }

    // 2. 엣지 그리기
    CPen penGray(PS_SOLID, 2, RGB(192, 192, 192));
    CPen penBlue(PS_SOLID, 5, RGB(0, 0, 255));

    for (const auto& edge : m_edges) {
        CPen* pOldPen = NULL;
        if (edge.color == RGB(0, 0, 255))
            pOldPen = pDrawDC->SelectObject(&penBlue);
        else
            pOldPen = pDrawDC->SelectObject(&penGray);

        pDrawDC->MoveTo(m_nodes[edge.u].pt);
        pDrawDC->LineTo(m_nodes[edge.v].pt);

        pDrawDC->SelectObject(pOldPen);
    }

    // 3. 노드 그리기
    for (const auto& node : m_nodes) {
        CBrush brush(node.color);
        CBrush* pOldBrush = pDrawDC->SelectObject(&brush);

        int r = 5;
        pDrawDC->Ellipse(node.pt.x - r, node.pt.y - r, node.pt.x + r, node.pt.y + r);

        pDrawDC->SelectObject(pOldBrush);
    }
}

void CShortestDistanceView::OnInitialUpdate()
{
    CView::OnInitialUpdate();

    if (m_image.IsNull()) return;

    int imgWidth = m_image.GetWidth();
    int imgHeight = m_image.GetHeight();

    CFrameWnd* pFrame = GetParentFrame();
    if (!pFrame) return;

    // 클라이언트 영역에 맞춰 창 크기 조정
    CRect rcClient, rcWindow;
    pFrame->GetClientRect(&rcClient);
    pFrame->GetWindowRect(&rcWindow);

    int diffW = rcWindow.Width() - rcClient.Width();
    int diffH = rcWindow.Height() - rcClient.Height();

    pFrame->SetWindowPos(NULL, 0, 0,
        imgWidth + diffW,
        imgHeight + diffH,
        SWP_NOMOVE | SWP_NOZORDER);
}

// [헬퍼] 거리 계산
double CShortestDistanceView::GetDistance(CPoint p1, CPoint p2)
{
    double dx = p1.x - p2.x;
    double dy = p1.y - p2.y;
    return sqrt(dx * dx + dy * dy);
}

// [헬퍼] 히트 테스트
int CShortestDistanceView::HitTest(CPoint pt)
{
    for (int i = 0; i < (int)m_nodes.size(); i++) {
        if (GetDistance(m_nodes[i].pt, pt) < 15.0) {
            return i;
        }
    }
    return -1;
}

// [핵심 2] 마우스 클릭
void CShortestDistanceView::OnLButtonDown(UINT nFlags, CPoint point)
{
    BOOL bCtrl = (GetKeyState(VK_CONTROL) & 0x8000);
    BOOL bShift = (GetKeyState(VK_SHIFT) & 0x8000);
    BOOL bAlt = (GetKeyState(VK_MENU) & 0x8000);

    // 1. Ctrl + Shift + Click : 최단 경로
    if (bCtrl && bShift) {
        int clickedIdx = HitTest(point);
        if (clickedIdx != -1) {
            if (m_iFirstSelect == -1) {
                m_iFirstSelect = clickedIdx;
                AfxMessageBox(_T("시작점 선택. 도착점을 선택하세요."));
            }
            else {
                if (m_iFirstSelect != clickedIdx) {
                    RunDijkstra(m_iFirstSelect, clickedIdx);

                    m_nodes[m_iFirstSelect].color = RGB(0, 255, 0);
                    m_nodes[clickedIdx].color = RGB(0, 255, 0);

                    m_iFirstSelect = -1;
                    Invalidate();
                }
            }
        }
    }
    // 2. Alt + Click : 엣지 연결
    else if (bAlt) {
        int clickedIdx = HitTest(point);
        if (clickedIdx != -1) {
            if (m_iFirstSelect == -1) {
                m_iFirstSelect = clickedIdx;
            }
            else {
                if (m_iFirstSelect != clickedIdx) {
                    double dist = GetDistance(m_nodes[m_iFirstSelect].pt, m_nodes[clickedIdx].pt);
                    m_edges.push_back(Edge(m_iFirstSelect, clickedIdx, dist));

                    m_nodes[m_iFirstSelect].color = RGB(255, 0, 0);
                    m_nodes[clickedIdx].color = RGB(255, 0, 0);

                    m_iFirstSelect = -1;
                    Invalidate();
                }
            }
        }
    }
    // 3. Ctrl + Click : 점 생성
    else if (bCtrl) {
        if (HitTest(point) == -1) {
            m_nodes.push_back(Node(point, (int)m_nodes.size()));
            Invalidate();
        }
    }
    else {
        m_iFirstSelect = -1;
    }

    CView::OnLButtonDown(nFlags, point);
}

// [핵심 3] 다익스트라
void CShortestDistanceView::RunDijkstra(int start, int end)
{
    int n = (int)m_nodes.size();

    // [중요] max 매크로 오류 방지를 위해 괄호 () 사용
    vector<double> dist(n, (numeric_limits<double>::max)());
    vector<int> parent(n, -1);

    // 인접 리스트 구성
    vector<vector<pair<int, double>>> adj(n);
    for (const auto& edge : m_edges) {
        adj[edge.u].push_back({ edge.v, edge.weight });
        adj[edge.v].push_back({ edge.u, edge.weight });
    }

    // 우선순위 큐
    priority_queue<pair<double, int>, vector<pair<double, int>>, greater<pair<double, int>>> pq;

    dist[start] = 0;
    pq.push({ 0, start });

    while (!pq.empty()) {
        double d = pq.top().first;
        int u = pq.top().second;
        pq.pop();

        if (d > dist[u]) continue;
        if (u == end) break;

        for (auto& neighbor : adj[u]) {
            int v = neighbor.first;
            double weight = neighbor.second;

            if (dist[u] + weight < dist[v]) {
                dist[v] = dist[u] + weight;
                parent[v] = u;
                pq.push({ dist[v], v });
            }
        }
    }

    if (dist[end] == (numeric_limits<double>::max)()) {
        AfxMessageBox(_T("경로가 존재하지 않습니다."));
        return;
    }

    // 엣지 색상 초기화
    for (auto& edge : m_edges) edge.color = RGB(192, 192, 192);

    // 경로 역추적 및 색칠
    int curr = end;
    CString strDist;
    strDist.Format(_T("최단 거리: %.2f"), dist[end]);
    AfxMessageBox(strDist);

    while (curr != -1) {
        int p = parent[curr];
        if (p != -1) {
            for (auto& edge : m_edges) {
                if ((edge.u == p && edge.v == curr) || (edge.u == curr && edge.v == p)) {
                    edge.color = RGB(0, 0, 255);
                }
            }
        }
        curr = p;
    }
}


// CShortestDistanceView 진단

#ifdef _DEBUG
void CShortestDistanceView::AssertValid() const
{
    CView::AssertValid();
}

void CShortestDistanceView::Dump(CDumpContext& dc) const
{
    CView::Dump(dc);
}

CShortestDistanceDoc* CShortestDistanceView::GetDocument() const // 디버그되지 않은 버전은 인라인으로 지정됩니다.
{
    ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(CShortestDistanceDoc)));
    return (CShortestDistanceDoc*)m_pDocument;
}
#endif //_DEBUG