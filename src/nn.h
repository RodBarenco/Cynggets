#pragma once
#include "genome.h"
#include <vector>
#include <random>
#include <cstring>
#include <algorithm>
#include <cmath>

// NN mapping: deterministic weights derived from genome bytes using a seeded PRNG.
// Topology: inputs fixed (8) -> (1..4 hidden layers) -> outputs fixed (4)
// Total neurons in genome (nnNeurons) is distributed across hidden layers.

struct NN {
    int nInputs = 8;
    int nOutputs = 4;
    std::vector<int> layers; // includes hidden layer sizes only
    std::vector<float> weights; // flattened: for each layer L: (in_size+1)*out_size
    // helper buffers to avoid allocations per forward
    std::vector<std::vector<float>> buffers;

    static NN fromGenome(const Genome &g) {
        NN net;
        int hiddenLayers = (int)g.nnLayers() + 1; // map 0..3 -> 1..4
        int totalHiddenNeurons = std::max(1, (int)g.nnNeurons());
        // distribute evenly
        net.layers.resize(hiddenLayers);
        int base = totalHiddenNeurons / hiddenLayers;
        int rem = totalHiddenNeurons % hiddenLayers;
        for (int i=0;i<hiddenLayers;++i) net.layers[i] = base + (i < rem ? 1 : 0);

        // seed PRNG from genome bytes for deterministic weights
        uint32_t seed = 0;
        for (auto b : g.data) seed = seed * 31u + b;
        std::mt19937 rng(seed);
        std::uniform_real_distribution<float> dist(-1.0f, 1.0f);

        // prepare weights
        int in = net.nInputs;
        for (int l=0;l<hiddenLayers;++l) {
            int out = net.layers[l];
            net.weights.resize(net.weights.size() + (in + 1) * out);
            for (int i=0;i<(in+1)*out;++i) net.weights[net.weights.size() - (in+1)*out + i] = dist(rng);
            in = out;
        }
        // final output layer
        int out = net.nOutputs;
        net.weights.resize(net.weights.size() + (in + 1) * out);
        for (int i=0;i<(in+1)*out;++i) net.weights[net.weights.size() - (in+1)*out + i] = dist(rng);

        // prepare buffers
        net.buffers.resize(hiddenLayers + 1);
        for (int i=0;i<hiddenLayers;++i) net.buffers[i].resize(net.layers[i]);
        net.buffers.back().resize(net.nOutputs);

        return net;
    }

    // Optimized forward: inputs pointer length must be >= nInputs
    // outputs pointer length must be >= nOutputs
    void forward(const float* inputs, float* outputs) {
        const float *inPtr = inputs;
        int weightPos = 0;
        // hidden layers
        for (size_t li=0; li<layers.size(); ++li) {
            int outN = layers[li];
            int inN = (li==0) ? nInputs : layers[li-1];
            float* outBuf = buffers[li].data();
            // for each output neuron
            for (int o=0;o<outN;++o) {
                float acc = 0.0f;
                const float* w = &weights[weightPos + o*(inN+1)];
                for (int i=0;i<inN;++i) acc += w[i] * inPtr[i];
                acc += w[inN]; // bias
                // activation tanh
                outBuf[o] = std::tanh(acc);
            }
            weightPos += (inN + 1) * outN;
            inPtr = outBuf; // next layer input
        }
        // final output layer
        int inN = layers.empty() ? nInputs : layers.back();
        int outN = nOutputs;
        const float* wbase = &weights[weightPos];
        for (int o=0;o<outN;++o) {
            float acc = 0.0f;
            const float* w = wbase + o*(inN+1);
            for (int i=0;i<inN;++i) acc += w[i] * inPtr[i];
            acc += w[inN];
            outputs[o] = std::tanh(acc);
        }
    }
};