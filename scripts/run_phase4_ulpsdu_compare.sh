#!/bin/bash
cd ~/Downloads/ns-allinone-3.41/ns-3.41

rm phase4_summary_psdu250.csv phase4_flows_psdu250.csv phase4_stations_psdu250.csv 2>/dev/null
rm phase4_summary_psdu500.csv phase4_flows_psdu500.csv phase4_stations_psdu500.csv 2>/dev/null
rm phase4_summary_psdu1000.csv phase4_flows_psdu1000.csv phase4_stations_psdu1000.csv 2>/dev/null

./ns3 run "scratch/phase3_uora --nSta=40 --simulationTime=3 --noiseFigure=7 --mcs=7 --channelWidth=40 --guardIntervalNs=800 --antennas=2 --spatialStreams=2 --ulPsduSize=250 --maxCreditsUs=1000 --minDistance=2 --maxDistance=20 --intervalMs=100 --packetSize=93 --enableUlOfdma=1 --enableBsrp=1 --useCentral26TonesRus=1 --flowCsv=phase4_flows_psdu250.csv --summaryCsv=phase4_summary_psdu250.csv --stationCsv=phase4_stations_psdu250.csv"

./ns3 run "scratch/phase3_uora --nSta=40 --simulationTime=3 --noiseFigure=7 --mcs=7 --channelWidth=40 --guardIntervalNs=800 --antennas=2 --spatialStreams=2 --ulPsduSize=500 --maxCreditsUs=1000 --minDistance=2 --maxDistance=20 --intervalMs=100 --packetSize=93 --enableUlOfdma=1 --enableBsrp=1 --useCentral26TonesRus=1 --flowCsv=phase4_flows_psdu500.csv --summaryCsv=phase4_summary_psdu500.csv --stationCsv=phase4_stations_psdu500.csv"

./ns3 run "scratch/phase3_uora --nSta=40 --simulationTime=3 --noiseFigure=7 --mcs=7 --channelWidth=40 --guardIntervalNs=800 --antennas=2 --spatialStreams=2 --ulPsduSize=1000 --maxCreditsUs=1000 --minDistance=2 --maxDistance=20 --intervalMs=100 --packetSize=93 --enableUlOfdma=1 --enableBsrp=1 --useCentral26TonesRus=1 --flowCsv=phase4_flows_psdu1000.csv --summaryCsv=phase4_summary_psdu1000.csv --stationCsv=phase4_stations_psdu1000.csv"

echo "========== UlPsduSize 250 =========="
cat phase4_summary_psdu250.csv

echo ""
echo "========== UlPsduSize 500 =========="
cat phase4_summary_psdu500.csv

echo ""
echo "========== UlPsduSize 1000 =========="
cat phase4_summary_psdu1000.csv