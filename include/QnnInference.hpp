#pragma once
#pragma push_macro("interface")
#undef interface

#include <string>
#include <vector>
#include <iostream>
#include <windows.h>

// QNN Headers
#include "QnnCommon.h"
#include "QnnTypes.h"
#include "QnnBackend.h"
#include "QnnContext.h"
#include "QnnGraph.h"
#include "QnnLog.h"
#include "QnnInterface.h"

// WrapperUtils for GraphInfo_t
#include "QnnWrapperUtils.hpp"

#pragma pop_macro("interface")

using namespace qnn_wrapper_api;

// ComposeGraphs function pointer type
typedef ModelError_t (*ComposeGraphsFn_t)(
    Qnn_BackendHandle_t,
    QNN_INTERFACE_VER_TYPE,
    Qnn_ContextHandle_t,
    const GraphConfigInfo_t**,
    const uint32_t,
    GraphInfo_t***,
    uint32_t*,
    bool,
    QnnLog_Callback_t,
    QnnLog_Level_t);

typedef ModelError_t (*FreeGraphInfoFn_t)(
    GraphInfo_t***,
    uint32_t);

class QnnInference {
public:
    HMODULE m_backendHandle = nullptr;
    HMODULE m_modelHandle   = nullptr;

    Qnn_BackendHandle_t m_backend = nullptr;
    Qnn_ContextHandle_t m_context = nullptr;
    Qnn_LogHandle_t     m_log     = nullptr;

    QnnBackend_FreeFn_t   m_backendFree    = nullptr;
    QnnContext_FreeFn_t   m_contextFree    = nullptr;
    QnnGraph_FinalizeFn_t m_graphFinalize  = nullptr;
    QnnGraph_ExecuteFn_t  m_graphExecute   = nullptr;
    QnnLog_FreeFn_t       m_logFree        = nullptr;

    GraphInfo_t** m_graphsInfo  = nullptr;
    uint32_t      m_graphsCount = 0;

    bool m_initialized = false;

    std::vector<float> m_outputBuffer;
    std::vector<float> m_inputBuffer;   

    bool initialize(const std::string& backendPath,
                    const std::string& modelPath) {

        // 1. Load backend DLL
        m_backendHandle = LoadLibraryA(backendPath.c_str());
        if (!m_backendHandle) {
            std::cerr << "[QNN] Failed to load backend: "
                      << backendPath << std::endl;
            return false;
        }
        std::cout << "[QNN] Backend DLL loaded!" << std::endl;

        // 2. Load model DLL
        m_modelHandle = LoadLibraryA(modelPath.c_str());
        if (!m_modelHandle) {
            std::cerr << "[QNN] Failed to load model: "
                      << modelPath << std::endl;
            return false;
        }
        std::cout << "[QNN] Model DLL loaded!" << std::endl;

        // 3. Get interface providers
        auto getProviders = (Qnn_ErrorHandle_t (*)(
            const QnnInterface_t***, uint32_t*))
            GetProcAddress(m_backendHandle,
                           "QnnInterface_getProviders");
        if (!getProviders) {
            std::cerr << "[QNN] QnnInterface_getProviders not found"
                      << std::endl;
            return false;
        }

        const QnnInterface_t** providers = nullptr;
        uint32_t numProviders = 0;
        if (getProviders(&providers, &numProviders) != QNN_SUCCESS
            || numProviders == 0 || !providers) {
            std::cerr << "[QNN] No providers found" << std::endl;
            return false;
        }
        std::cout << "[QNN] Got " << numProviders
                  << " provider(s)" << std::endl;

        // 4. Extract interface functions from provider
        auto& qnn = providers[0]->QNN_INTERFACE_VER_NAME;

        // Store function pointers
        m_backendFree   = qnn.backendFree;
        m_contextFree   = qnn.contextFree;
        m_graphFinalize = qnn.graphFinalize;
        m_graphExecute  = qnn.graphExecute;
        m_logFree       = qnn.logFree;

        // 5. Create log
        if (qnn.logCreate) {
            qnn.logCreate(nullptr, QNN_LOG_LEVEL_WARN, &m_log);
            std::cout << "[QNN] Log created!" << std::endl;
        }

        // 6. Create backend
        if (!qnn.backendCreate) {
            std::cerr << "[QNN] backendCreate not found" << std::endl;
            return false;
        }
        if (qnn.backendCreate(m_log, nullptr, &m_backend)
            != QNN_SUCCESS) {
            std::cerr << "[QNN] backendCreate failed" << std::endl;
            return false;
        }
        std::cout << "[QNN] Backend created!" << std::endl;

        // 7. Create context
        if (!qnn.contextCreate) {
            std::cerr << "[QNN] contextCreate not found" << std::endl;
            return false;
        }
        if (qnn.contextCreate(
                m_backend, nullptr, nullptr, &m_context)
            != QNN_SUCCESS) {
            std::cerr << "[QNN] contextCreate failed" << std::endl;
            return false;
        }
        std::cout << "[QNN] Context created!" << std::endl;

        // 8. Get composeGraphs from model DLL
        auto composeGraphs = (ComposeGraphsFn_t)
            GetProcAddress(m_modelHandle,
                           "QnnModel_composeGraphs");
        if (!composeGraphs) {
            std::cerr << "[QNN] QnnModel_composeGraphs not found"
                      << std::endl;
            return false;
        }

        // 9. Compose graphs
        ModelError_t merr = composeGraphs(
            m_backend,
            providers[0]->QNN_INTERFACE_VER_NAME,
            m_context,
            nullptr, 0,
            &m_graphsInfo,
            &m_graphsCount,
            false,
            nullptr,
            QNN_LOG_LEVEL_WARN);

        if (merr != MODEL_NO_ERROR) {
            std::cerr << "[QNN] composeGraphs failed: "
                      << merr << std::endl;
            return false;
        }
        std::cout << "[QNN] Graphs composed: "
                  << m_graphsCount << std::endl;

        // 10. Finalize graph
        if (!m_graphFinalize) {
            std::cerr << "[QNN] graphFinalize not found" << std::endl;
            return false;
        }
        if (m_graphFinalize(
                m_graphsInfo[0]->graph, nullptr, nullptr)
            != QNN_SUCCESS) {
            std::cerr << "[QNN] graphFinalize failed" << std::endl;
            return false;
        }
        std::cout << "[QNN] Graph finalized! Ready for inference."
                  << std::endl;

        {
            GraphInfo_t* g = m_graphsInfo[0];

            // --- output buffer ---
            uint32_t outElems = 1;
            Qnn_Tensor_t& outDesc = g->outputTensors[0];
            for (uint32_t d = 0; d < outDesc.v1.rank; ++d)
                outElems *= outDesc.v1.dimensions[d];
            m_outputBuffer.assign(outElems, 0.0f);
            std::cout << "[QNN] Output buffer allocated: "
                      << outElems << " floats" << std::endl;

            // --- input buffer ---
            uint32_t inElems = 1;
            Qnn_Tensor_t& inDesc = g->inputTensors[0];
            for (uint32_t d = 0; d < inDesc.v1.rank; ++d)
                inElems *= inDesc.v1.dimensions[d];
            m_inputBuffer.assign(inElems, 0.0f);
            std::cout << "[QNN] Input  buffer allocated: "
                      << inElems << " floats" << std::endl;
        }

        m_initialized = true;
        return true;
    }

    
    std::vector<float> infer(const std::vector<float>& inputData) {
        if (!m_initialized || !m_graphExecute) {
            std::cerr << "[QNN] Not initialized!" << std::endl;
            return {};
        }

        GraphInfo_t* g = m_graphsInfo[0];

        // -- Input --
        // Copy caller data into our stable buffer
        if (inputData.size() != m_inputBuffer.size()) {
            std::cerr << "[QNN] Input size mismatch: got "
                      << inputData.size() << " expected "
                      << m_inputBuffer.size() << std::endl;
            return {};
        }
        std::copy(inputData.begin(), inputData.end(), m_inputBuffer.begin());

        Qnn_Tensor_t inputTensor  = g->inputTensors[0];
        inputTensor.v1.memType    = QNN_TENSORMEMTYPE_RAW;
        inputTensor.v1.clientBuf.data     = m_inputBuffer.data();
        inputTensor.v1.clientBuf.dataSize =
            (uint32_t)(m_inputBuffer.size() * sizeof(float));

        // -- Output --
        // Zero the buffer, then point the tensor directly at it
        std::fill(m_outputBuffer.begin(), m_outputBuffer.end(), 0.0f);

        Qnn_Tensor_t outputTensor  = g->outputTensors[0];
        outputTensor.v1.memType    = QNN_TENSORMEMTYPE_RAW;
        outputTensor.v1.clientBuf.data     = m_outputBuffer.data();
        outputTensor.v1.clientBuf.dataSize =
            (uint32_t)(m_outputBuffer.size() * sizeof(float));

        // -- Execute --
        Qnn_Tensor_t inputs[]  = {inputTensor};
        Qnn_Tensor_t outputs[] = {outputTensor};

        Qnn_ErrorHandle_t err = m_graphExecute(
            g->graph,
            inputs,  1,
            outputs, 1,
            nullptr, nullptr);

        if (err != QNN_SUCCESS) {
            std::cerr << "[QNN] graphExecute failed: "
                      << err << std::endl;
            return {};
        }

        // Return a copy so the caller owns its data
        return m_outputBuffer;
    }

    void cleanup() {
        if (m_contextFree && m_context)
            m_contextFree(m_context, nullptr);
        if (m_backendFree && m_backend)
            m_backendFree(m_backend);
        if (m_logFree && m_log)
            m_logFree(m_log);
        if (m_modelHandle)
            FreeLibrary(m_modelHandle);
        if (m_backendHandle)
            FreeLibrary(m_backendHandle);
        m_initialized = false;
    }
};