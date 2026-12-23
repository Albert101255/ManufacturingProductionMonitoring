# Live CLI Demonstration Transcript

Captured directly from `./production_monitor` using the 120-row sample dataset (`data/sample_data.csv`: 5 lines × 3 shifts × 8 hours).

```text

================================================================
  MANUFACTURING PRODUCTION MONITORING SYSTEM (AUTOMOTIVE)
================================================================
   1. Add Production Record
   2. View All Production Records
   3. Search Production Records
   4. Generate Shift Production Report
   5. View Production Line Rankings
   6. View Quality Rejection Alerts
   7. Export Production Data to CSV
   8. Run Search Performance Benchmark
   9. Load Sample Dataset
  10. View Application Statistics
  11. Exit
----------------------------------------------------------------
  Select menu option (1-11): 
================================================================================================
  LOAD SAMPLE DATASET
================================================================================================
  [Success] Loaded 120 new sample records across Lines L01-L05.
  Total stored records: 120

================================================================
  MANUFACTURING PRODUCTION MONITORING SYSTEM (AUTOMOTIVE)
================================================================
   1. Add Production Record
   2. View All Production Records
   3. Search Production Records
   4. Generate Shift Production Report
   5. View Production Line Rankings
   6. View Quality Rejection Alerts
   7. Export Production Data to CSV
   8. Run Search Performance Benchmark
   9. Load Sample Dataset
  10. View Application Statistics
  11. Exit
----------------------------------------------------------------
  Select menu option (1-11): 
================================================================================================
  SHIFT PRODUCTION REPORT
================================================================================================
  Filter by Date (YYYY-MM-DD, or leave blank for all):   Filter by Line ID (L01-L05, or leave blank for all):   Filter by Shift (Morning/Afternoon/Night, or leave blank for all): ------------------------------------------------------------------------------------------------------------------------
Date        Line  Shift       Slots  Target  Actual  Accept  Reject     Diff   Ach(%)   Rej(%) Down(m)  Status        
------------------------------------------------------------------------------------------------------------------------
2026-12-22  L01   Afternoon       8     800     784     760      24      -16    98.00     3.06      40  Below Target  
2026-12-22  L01   Morning         8     800     780     753      27      -20    97.50     3.46      55  Below Target  
2026-12-22  L01   Night           8     800     762     738      24      -38    95.25     3.15      65  Below Target  
2026-12-22  L02   Afternoon       8     880     898     874      24       18   102.05     2.67      19  Above Target  
2026-12-22  L02   Morning         8     960     981     957      24       21   102.19     2.45      12  Above Target  
2026-12-22  L02   Night           8     840     853     829      24       13   101.55     2.81      27  Above Target  
2026-12-22  L03   Afternoon       8     720     661     610      51      -59    91.81     7.72     123  Below Target   [ALERT]
2026-12-22  L03   Morning         8     720     693     661      32      -27    96.25     4.62      68  Below Target  
2026-12-22  L03   Night           8     720     692     668      24      -28    96.11     3.47      76  Below Target  
2026-12-22  L04   Afternoon       8     680     653     637      16      -27    96.03     2.45      50  Below Target  
2026-12-22  L04   Morning         8     680     675     659      16       -5    99.26     2.37      26  Below Target  
2026-12-22  L04   Night           8     640     531     517      14     -109    82.97     2.64     118  Below Target  
2026-12-22  L05   Afternoon       8     880     863     839      24      -17    98.07     2.78      30  Below Target  
2026-12-22  L05   Morning         8     880     872     848      24       -8    99.09     2.75      17  Below Target  
2026-12-22  L05   Night           8     880     842     813      29      -38    95.68     3.44      63  Below Target  
------------------------------------------------------------------------------------------------------------------------

================================================================
  MANUFACTURING PRODUCTION MONITORING SYSTEM (AUTOMOTIVE)
================================================================
   1. Add Production Record
   2. View All Production Records
   3. Search Production Records
   4. Generate Shift Production Report
   5. View Production Line Rankings
   6. View Quality Rejection Alerts
   7. Export Production Data to CSV
   8. Run Search Performance Benchmark
   9. Load Sample Dataset
  10. View Application Statistics
  11. Exit
----------------------------------------------------------------
  Select menu option (1-11): 
================================================================================================
  PRODUCTION LINE RANKINGS (SELECTION SORT)
================================================================================================
  Filter by Date (YYYY-MM-DD, or leave blank for all dates):   Ranking Criteria: 1) Target Achievement % (Desc)  2) Total Actual Production (Desc)
  Algorithm Used  : Manual Selection Sort (O(L^2) where L = 5 lines)

------------------------------------------------------------------------------------------------
Rank  Line        Target    Actual  Accepted  Rejected   Achiev(%)   Reject(%) Downtime(m)
------------------------------------------------------------------------------------------------
1     L02           2680      2732      2660        72      101.94        2.64          58
2     L05           2640      2577      2500        77       97.61        2.99         110
3     L01           2400      2326      2251        75       96.92        3.22         160
4     L03           2160      2046      1939       107       94.72        5.23         267
5     L04           2000      1859      1813        46       92.95        2.47         194
------------------------------------------------------------------------------------------------

================================================================
  MANUFACTURING PRODUCTION MONITORING SYSTEM (AUTOMOTIVE)
================================================================
   1. Add Production Record
   2. View All Production Records
   3. Search Production Records
   4. Generate Shift Production Report
   5. View Production Line Rankings
   6. View Quality Rejection Alerts
   7. Export Production Data to CSV
   8. Run Search Performance Benchmark
   9. Load Sample Dataset
  10. View Application Statistics
  11. Exit
----------------------------------------------------------------
  Select menu option (1-11): 
================================================================================================
  PRODUCTION LINE RANKINGS (SELECTION SORT)
================================================================================================
  Filter by Date (YYYY-MM-DD, or leave blank for all dates):   [Info] No production records found for date 2099-01-01.

================================================================
  MANUFACTURING PRODUCTION MONITORING SYSTEM (AUTOMOTIVE)
================================================================
   1. Add Production Record
   2. View All Production Records
   3. Search Production Records
   4. Generate Shift Production Report
   5. View Production Line Rankings
   6. View Quality Rejection Alerts
   7. Export Production Data to CSV
   8. Run Search Performance Benchmark
   9. Load Sample Dataset
  10. View Application Statistics
  11. Exit
----------------------------------------------------------------
  Select menu option (1-11): 
================================================================================================
  QUALITY REJECTION ALERTS (THRESHOLD: STRICTLY > 5.00%)
================================================================================================

  INDIVIDUAL HOURLY RECORD ALERTS (10 found)
--------------------------------------------------------------------------------------------------------
Line  Machine      Date        Shift      Hour           Rejected    Actual    Rej(%)  Alert Status     
--------------------------------------------------------------------------------------------------------
L01   M101         2026-12-22  Morning    09:00-10:00           5        95      5.26  ALERT (>5%)      
L03   M302         2026-12-22  Afternoon  14:00-15:00           8        80     10.00  ALERT (>5%)      
L03   M302         2026-12-22  Afternoon  15:00-16:00           7        85      8.24  ALERT (>5%)      
L03   M302         2026-12-22  Afternoon  16:00-17:00           6        82      7.32  ALERT (>5%)      
L03   M302         2026-12-22  Afternoon  17:00-18:00           6        84      7.14  ALERT (>5%)      
L03   M302         2026-12-22  Afternoon  18:00-19:00           6        80      7.50  ALERT (>5%)      
L03   M302         2026-12-22  Afternoon  19:00-20:00           6        86      6.98  ALERT (>5%)      
L03   M302         2026-12-22  Afternoon  20:00-21:00           6        83      7.23  ALERT (>5%)      
L03   M302         2026-12-22  Afternoon  21:00-22:00           6        81      7.41  ALERT (>5%)      
L05   M503         2026-12-22  Night      01:00-02:00           8       104      7.69  ALERT (>5%)      
--------------------------------------------------------------------------------------------------------

  AGGREGATED SHIFT-LEVEL ALERTS (1 found)
--------------------------------------------------------------------------------------------------------
Line  Machine      Date        Shift      Hour           Rejected    Actual    Rej(%)  Alert Status     
--------------------------------------------------------------------------------------------------------
L03   ALL (Shift)  2026-12-22  Afternoon  Full Shift           51       661      7.72  SHIFT ALERT (>5%)
--------------------------------------------------------------------------------------------------------

  Quality Alert Summary:
    Total Hourly Records Checked : 120
    Hourly Record Alerts (>5%)   : 10
    Aggregated Shift Alerts (>5%): 1

================================================================
  MANUFACTURING PRODUCTION MONITORING SYSTEM (AUTOMOTIVE)
================================================================
   1. Add Production Record
   2. View All Production Records
   3. Search Production Records
   4. Generate Shift Production Report
   5. View Production Line Rankings
   6. View Quality Rejection Alerts
   7. Export Production Data to CSV
   8. Run Search Performance Benchmark
   9. Load Sample Dataset
  10. View Application Statistics
  11. Exit
----------------------------------------------------------------
  Select menu option (1-11): 
================================================================================================
  SEARCH PRODUCTION RECORDS (MACHINE + DATE + SHIFT)
================================================================================================
  1. Linear Search (O(n) on unsorted records)
  2. Binary Search (O(log n) on sorted composite-key copy)
  3. Compare Both Methods
  4. Return to Main Menu
  Select search method (1-4):   Enter Machine ID (e.g., M101):   Enter Date (YYYY-MM-DD):   Enter Shift (Morning/Afternoon/Night): 
  Search Criteria -> Machine: M101 | Date: 2026-12-22 | Shift: Morning
  Linear Search Time : 2.674 us (Matches: 8)
  Sort Copy Time     : 39.087 us
  Binary Search Time : 1.781 us (Matches: 8)
  Result Equivalence : VERIFIED (Identical)
--------------------------------------------------------------------------------------------------------
Line  Machine  Shift      Date        Hour           Target  Actual  Accepted  Rejected   Rej(%) Down(m)
--------------------------------------------------------------------------------------------------------
L01   M101     Morning    2026-12-22  06:00-07:00       100      98        95         3     3.06       5
L01   M101     Morning    2026-12-22  07:00-08:00       100     102        99         3     2.94       0
L01   M101     Morning    2026-12-22  08:00-09:00       100     100        96         4     4.00       5
L01   M101     Morning    2026-12-22  09:00-10:00       100      95        90         5     5.26      15
L01   M101     Morning    2026-12-22  10:00-11:00       100     100        95         5     5.00       0
L01   M101     Morning    2026-12-22  11:00-12:00       100      96        94         2     2.08      10
L01   M101     Morning    2026-12-22  12:00-13:00       100      99        96         3     3.03       5
L01   M101     Morning    2026-12-22  13:00-14:00       100      90        88         2     2.22      15
--------------------------------------------------------------------------------------------------------
  Total Records Displayed: 8

================================================================
  MANUFACTURING PRODUCTION MONITORING SYSTEM (AUTOMOTIVE)
================================================================
   1. Add Production Record
   2. View All Production Records
   3. Search Production Records
   4. Generate Shift Production Report
   5. View Production Line Rankings
   6. View Quality Rejection Alerts
   7. Export Production Data to CSV
   8. Run Search Performance Benchmark
   9. Load Sample Dataset
  10. View Application Statistics
  11. Exit
----------------------------------------------------------------
  Select menu option (1-11): 
================================================================================================
  EXPORT PRODUCTION DATA TO CSV
================================================================================================
  1. Export All Production Records
  2. Export Records for Selected Date
  3. Export Records for Selected Shift
  4. Export Production Line Summaries
  5. Export Quality Rejection Alerts
  6. Export Shift Summary Report
  7. Return to Main Menu
  Select export type (1-7):   Enter output CSV path (e.g., reports/export.csv):   [Success] CSV report successfully exported to: reports/demo_shift_report.csv

================================================================
  MANUFACTURING PRODUCTION MONITORING SYSTEM (AUTOMOTIVE)
================================================================
   1. Add Production Record
   2. View All Production Records
   3. Search Production Records
   4. Generate Shift Production Report
   5. View Production Line Rankings
   6. View Quality Rejection Alerts
   7. Export Production Data to CSV
   8. Run Search Performance Benchmark
   9. Load Sample Dataset
  10. View Application Statistics
  11. Exit
----------------------------------------------------------------
  Select menu option (1-11): 
  Exiting Manufacturing Production Monitoring System. Goodbye.
```
