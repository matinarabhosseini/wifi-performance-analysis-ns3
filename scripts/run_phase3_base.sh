#!/bin/bash
cd ~/Downloads/ns-allinone-3.41/ns-3.41

rm phase3_summary_base.csv phase3_flows_base.csv phase3_stations_base.csv phase3_run_base.log 2>/dev/null

./ns3 run "scratch/phase3_uora --nSta=40 --simulationTime=3 --noiseFigure=7 --mcs=7 --channelWidth=40 --guardIntervalNs=800 --antennas=2 --spatialStreams=2 --ulPsduSize=500 --maxCreditsUs=1000 --minDistance=2 --maxDistance=20 --intervalMs=100 --packetSize=93 --enableUlOfdma=1 --enableBsrp=1 --useCentral26TonesRus=1 --flowCsv=phase3_flows_base.csv --summaryCsv=phase3_summary_base.csv --stationCsv=phase3_stations_base.csv" 2>&1 | tee phase3_run_base.log

echo "EXIT_CODE:${PIPESTATUS[0]}"
ls -l phase3_*base.csv 2>/dev/null