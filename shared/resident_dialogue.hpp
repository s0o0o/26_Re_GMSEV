#pragma once
#include "town_walk_quest.hpp"
// Local, authored content only. Reading dialogue never advances a quest.
namespace resident_dialogue {
using Stage=town_walk_quest::Stage;
inline const wchar_t* greeting(int type,int page){
    const bool second=page==1;
    switch(type){
    case 100:return second?L"길을 익히면 모험도 든든해져!\nR로 돌아오고 M으로 지도를 봐.":L"어서 와! 오늘 탐험 대장은 너야.\n필드의 다섯 표식을 찾아보자!";
    case 101:return second?L"마음에 드는 모습으로 걸으면\n익숙한 길도 새롭게 보일 거야.":L"안녕. 오늘 바람이 참 부드럽다.\n작은 풍경도 천천히 살펴봐.";
    case 102:return second?L"돌아올 자리는 여기 있어...\n서두르지 말고 쉬었다 가...":L"쿨쿨... 발소리 들었어...\n모험도 좋지만 잠깐 쉬어 가...";
    default:return L"";
    }
}
inline const wchar_t* walk(Stage stage,unsigned progress,int page=0){
    const bool second=page==1;
    switch(stage){
    case Stage::Available:return second?L"길을 먼저 익히는 게 대장의 기본!\n[Q]로 부탁을 받고 다녀와.":L"꽃길(1)과 강가(2)를 둘러보고\n돌아와 산책 이야기를 들려줄래?";
    case Stage::Active:
        if(second)return L"지도를 펼쳐 방향부터 확인해 봐.\n길을 잃어도 R로 돌아오면 돼!";
        return progress==0?L"아직 두 곳 모두 남았구나!\n꽃길(1)과 강가(2)를 찾아봐.":progress==1?L"한 곳은 다녀왔구나! 산책 1/2.\n나머지 한 곳도 둘러보고 와.":L"두 곳의 발자국이 모였구나!\n[Q]로 진행 상태를 확인해 줘.";
    case Stage::Ready:return second?L"첫 모험은 어땠어? 궁금한걸!\n[Q]로 내게 이야기해 줘.":L"두 곳 모두 둘러봤구나! 잘했어.\n[Q]로 산책 이야기를 보고해 줘.";
    case Stage::Reported:return second?L"기록은 이번 접속 동안 남아.\n이제 꽃과 물결도 살펴보자!":L"네 이야기를 들으니 나도 신나!\n이번 접속의 산책 의뢰를 마쳤어.";
    }
    return L"";
}
inline const wchar_t* experience(int type,Stage stage,bool inspected,bool completed,int page=0){
    if(type!=100 && type!=101)return L"";
    const bool pashmina=type==101,second=page==1;
    switch(stage){
    case Stage::Available:
        if(second)return pashmina?L"작은 흔적에도 이야기가 있겠지?\n[Q]로 부탁을 받고 다녀와 줄래?":L"걷기 다음은 자세히 살펴볼 차례!\n[Q]로 부탁을 받고 출발하자.";
        return pashmina?L"절벽(3)은 E로 조사해 줄래?\n그루터기(4)는 E를 열고 F로 체험해.":L"꽃길(1)은 E로 조사해 줘.\n강가(2)는 E를 열고 F로 체험해!";
    case Stage::Active:
        if(second)return pashmina?L"J 수첩에 남긴 기록을 살펴봐.\n돌아오면 네 이야기를 듣고 싶어.":L"조사는 E, 체험은 E 다음 F야.\nJ 수첩으로 남은 일을 확인해!";
        if(inspected && completed)return pashmina?L"두 곳의 기록이 모두 모였네.\n[Q]로 진행 상태를 확인해 줘.":L"조사와 체험 기록이 모였어!\n[Q]로 진행 상태를 확인해 줘.";
        if(!inspected && !completed)return pashmina?L"절벽 조사와 그루터기 체험이 남았어.\n서두르지 말고 천천히 다녀와.":L"꽃길 조사와 강가 체험이 남았어!\n표식 가까이에서 E를 눌러 봐.";
        if(!inspected)return pashmina?L"그루터기의 느낌은 어땠어?\n이제 절벽(3)을 E로 조사해 줘.":L"강가 체험은 끝났구나!\n이제 꽃길(1)을 E로 조사해 줘.";
        return pashmina?L"절벽의 작은 흔적을 찾았구나.\n그루터기(4)에서 E 다음 F로 체험해.":L"꽃길 조사는 끝났구나!\n강가(2)에서 E 다음 F로 체험해.";
    case Stage::Ready:return second?(pashmina?L"작은 발견도 소중한 이야기야.\n[Q]로 내게 들려주면 좋겠어.":L"네 탐험담을 들을 준비 됐어!\n[Q]로 내게 보고해 줘."):(pashmina?L"두 곳의 이야기가 준비됐구나.\n[Q]로 내게 체험 이야기를 들려줘.":L"조사와 체험을 모두 해냈구나!\n[Q]로 체험 이야기를 보고해 줘.");
    case Stage::Reported:return second?(pashmina?L"다음 산책에도 작은 풍경을 찾아봐.\n이번 접속의 기록은 수첩에 남아.":L"오늘도 탐험 대장답게 해냈네!\n이번 접속의 기록은 수첩에 남아."):(pashmina?L"네 이야기에 풍경이 그려지는 것 같아.\n이번 접속의 내 의뢰를 마쳤어.":L"꽃과 물결 이야기를 들으니 신나!\n이번 접속의 체험 의뢰를 마쳤어.");
    }
    return L"";
}
}
