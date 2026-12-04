using System;

namespace Fm08Workbench {
 public enum WindowInterval { InPlay=0, HalfTime=1 }
 public enum WindowResult { Applied, Replay, ScopeMismatch, InvalidEvent, ClosedOrOldSeries, TotalLimit, WindowLimit, NativeRejected, ReentrantOperation }

 public sealed class WindowScope {
  public readonly long WorldGeneration, MatchId;
  public readonly int CompetitionUid, TeamUid;
  public WindowScope(long world,long match,int competition,int team) {
   if(world<=0||match<=0||competition<=0||team<=0)throw new ArgumentException("Positive stable scope identities required");
   WorldGeneration=world;MatchId=match;CompetitionUid=competition;TeamUid=team;
  }
  public bool Same(WindowScope other) {
   return other!=null&&WorldGeneration==other.WorldGeneration&&MatchId==other.MatchId&&CompetitionUid==other.CompetitionUid&&TeamUid==other.TeamUid;
  }
 }

 public sealed class WindowSnapshot {
  public int Schema=1, UsedSubstitutions, UsedWindows, LastCount, LastInterval;
  public long WorldGeneration, MatchId, LastEventId, LastSeriesId;
  public int CompetitionUid, TeamUid;
  public bool SeriesClosed;
 }

 // Pure policy core only. The FM08 adapter must supply verified stoppage/phase IDs, not clock ticks.
 public sealed class SubstitutionWindowCore {
  readonly object sync=new object();
  readonly WindowScope scope;
  int used,windows,lastCount;
  long lastEvent,lastSeries;
  WindowInterval lastInterval;
  bool closed,inFlight;

  public SubstitutionWindowCore(WindowScope scope) {
   if(scope==null)throw new ArgumentNullException("scope");this.scope=scope;
  }

  WindowResult Check(WindowScope observed,long eventId,long seriesId,WindowInterval interval,int count) {
   if(!scope.Same(observed))return WindowResult.ScopeMismatch;
   if(inFlight)return WindowResult.ReentrantOperation;
   if(eventId<=0||seriesId<=0||count<1||count>5||!Enum.IsDefined(typeof(WindowInterval),interval))return WindowResult.InvalidEvent;
   if(eventId==lastEvent) {
    return seriesId==lastSeries&&interval==lastInterval&&count==lastCount ? WindowResult.Replay : WindowResult.InvalidEvent;
   }
   if(eventId<lastEvent)return WindowResult.InvalidEvent;
   bool sameSeries=seriesId==lastSeries;
   if(seriesId<lastSeries||(sameSeries&&(closed||lastInterval!=interval)))return WindowResult.ClosedOrOldSeries;
   if(used+count>5)return WindowResult.TotalLimit;
   if(interval==WindowInterval.InPlay&&!sameSeries&&windows>=3)return WindowResult.WindowLimit;
   return WindowResult.Applied;
  }

  // Call the original game operation only after allowance, then count only confirmed success.
  // Partial/unknown native failures require the adapter to stop; this core cannot roll back FM.
  public WindowResult Execute(WindowScope observed,long eventId,long seriesId,WindowInterval interval,int count,Func<bool> nativeOperation) {
   if(nativeOperation==null)throw new ArgumentNullException("nativeOperation");
   lock(sync) {
    WindowResult decision=Check(observed,eventId,seriesId,interval,count);
    if(decision!=WindowResult.Applied)return decision;
    bool success;
    inFlight=true;
    try { success=nativeOperation(); } finally { inFlight=false; }
    if(!success)return WindowResult.NativeRejected;
    if(interval==WindowInterval.InPlay&&seriesId!=lastSeries)windows++;
    used+=count;lastCount=count;lastEvent=eventId;lastSeries=seriesId;lastInterval=interval;closed=false;
    return WindowResult.Applied;
   }
  }

  public void CloseSeries(WindowScope observed,long seriesId) {
   lock(sync) {
    if(!scope.Same(observed)||inFlight||seriesId<=0||seriesId!=lastSeries)throw new InvalidOperationException("Wrong scope or active series");
    closed=true;
   }
  }

  public WindowSnapshot Snapshot() {
   lock(sync) {
    if(inFlight)throw new InvalidOperationException("Cannot snapshot unfinished native operation");
    return new WindowSnapshot {WorldGeneration=scope.WorldGeneration,MatchId=scope.MatchId,CompetitionUid=scope.CompetitionUid,TeamUid=scope.TeamUid,
     UsedSubstitutions=used,UsedWindows=windows,LastEventId=lastEvent,LastSeriesId=lastSeries,LastCount=lastCount,LastInterval=(int)lastInterval,SeriesClosed=closed};
   }
  }

  public static SubstitutionWindowCore Restore(WindowScope expected,WindowSnapshot s) {
   if(s==null||s.Schema!=1||s.UsedSubstitutions<0||s.UsedSubstitutions>5||s.UsedWindows<0||s.UsedWindows>3||s.UsedWindows>s.UsedSubstitutions||
      s.LastEventId<0||s.LastSeriesId<0||s.LastCount<0||s.LastCount>5||!Enum.IsDefined(typeof(WindowInterval),s.LastInterval)||
      (s.LastEventId==0&&(s.LastSeriesId!=0||s.UsedSubstitutions!=0||s.UsedWindows!=0||s.LastCount!=0||s.SeriesClosed))||
      (s.LastEventId>0&&(s.LastSeriesId==0||s.LastCount==0||s.UsedSubstitutions<s.LastCount)))throw new ArgumentException("Invalid window snapshot");
   var actual=new WindowScope(s.WorldGeneration,s.MatchId,s.CompetitionUid,s.TeamUid);
   if(expected==null||!expected.Same(actual))throw new ArgumentException("Snapshot belongs to another match,team,competition or world");
   var result=new SubstitutionWindowCore(expected);
   result.used=s.UsedSubstitutions;result.windows=s.UsedWindows;result.lastEvent=s.LastEventId;result.lastSeries=s.LastSeriesId;
   result.lastCount=s.LastCount;result.lastInterval=(WindowInterval)s.LastInterval;result.closed=s.SeriesClosed;
   return result;
  }
 }
}
