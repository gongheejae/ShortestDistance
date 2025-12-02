#pragma once

// [필수] 자료구조 및 알고리즘 헤더
#include <vector>
#include <queue>
#include <limits>
#include <utility>    // pair
#include <functional> // greater
#include <atlimage.h> // CImage

using namespace std;

// 노드 구조체
struct Node {
    CPoint pt;
    COLORREF color;
    int id;

    Node(CPoint p, int i) : pt(p), id(i), color(RGB(0, 0, 0)) {}
};

// 엣지 구조체
struct Edge {
    int u, v;
    double weight;
    COLORREF color;

    Edge(int _u, int _v, double _w) : u(_u), v(_v), weight(_w), color(RGB(192, 192, 192)) {}
};

class CShortestDistanceView : public CView
{
protected: // serialization에서만 만들어집니다.
    CShortestDistanceView() noexcept;
    DECLARE_DYNCREATE(CShortestDistanceView)

    // 특성입니다.
public:
    CShortestDistanceDoc* GetDocument() const;

protected:
    CImage m_image;                 // 배경 이미지
    vector<Node> m_nodes;           // 점들
    vector<Edge> m_edges;           // 선들

    int m_iFirstSelect;             // 선택 로직용
    vector<int> m_shortestPath;     // 최단 경로 저장용

    // 작업입니다.
public:
    // 헬퍼 함수
    int HitTest(CPoint pt);
    double GetDistance(CPoint p1, CPoint p2);
    void RunDijkstra(int start, int end);

    // 재정의입니다.
public:
    virtual void OnDraw(CDC* pDC);  // 이 함수를 재정의해서 그립니다.
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs);

    // 구현입니다.
public:
    virtual ~CShortestDistanceView();
#ifdef _DEBUG
    virtual void AssertValid() const;
    virtual void Dump(CDumpContext& dc) const;
#endif

protected:
    // 생성된 메시지 맵 함수
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    DECLARE_MESSAGE_MAP()

protected:
    virtual void OnInitialUpdate();
};

#ifndef _DEBUG  // ShortestDistanceView.cpp의 디버그 버전
inline CShortDistanceDoc* CShortDistanceView::GetDocument() const
{
    return reinterpret_cast<CShortDistanceDoc*>(m_pDocument);
}
#endif