/*
 * Copyright (C) 2026 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

package com.android.imsstack.its.util.bodyhelper;

import static android.telephony.ims.ImsCallForwardInfo.CDIV_CF_REASON_BUSY;
import static android.telephony.ims.ImsCallForwardInfo.CDIV_CF_REASON_NO_REPLY;
import static android.telephony.ims.ImsCallForwardInfo.CDIV_CF_REASON_NOT_REACHABLE;
import static android.telephony.ims.ImsCallForwardInfo.CDIV_CF_REASON_UNCONDITIONAL;

import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.CF_QUERY_RESP_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.CF_RULE_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.CF_SECTION_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.CF_SERV_CAP_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.CW_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.DEFAULT_CF_EXTRA_ACTIONS;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.DEFAULT_CFU_EXTRA_ACTIONS;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.DISABLED;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.ENTIRE_DOC_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.ICB_QUERY_RESP_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.ICB_RULE_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.ICB_SECTION_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.OCB_QUERY_RESP_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.OCB_RULE_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.OCB_SECTION_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.OIP_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.OIR_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.PRESENTATION_RESTRICTED;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.RULE_ID_BAOC_AUDIO;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.TIP_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.TIR_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.XMLNS_SS;

import android.telephony.ims.stub.ImsUtImplBase;

import com.android.imsstack.enabler.ssc.SscXmlFormat;

import java.util.LinkedHashMap;
import java.util.Map;

/**
 * A builder class to dynamically generate XML for Supplementary Service Control (SSC) tests
 * using templates from {@link SscXmlTemplate}.
 */
public class SscXmlBuilder {

    private boolean mCwActive = true;
    private boolean mCfActive = true;
    private int mNoReplyTimer = 25;

    private boolean mOipActive = true;
    private boolean mOirActive = true;
    private String mOirDefaultBehaviour = PRESENTATION_RESTRICTED;
    private boolean mTipActive = true;
    private boolean mTirActive = true;
    private String mTirDefaultBehaviour = PRESENTATION_RESTRICTED;
    private boolean mIcbActive = true;
    private boolean mOcbActive = true;

    // Use LinkedHashMap to preserve order of rules as in original XML
    private final Map<String, CfRuleState> mCfRules = new LinkedHashMap<>();
    private final Map<String, CbRuleState> mIcbRules = new LinkedHashMap<>();
    private final Map<String, CbRuleState> mOcbRules = new LinkedHashMap<>();

    private static class CfRuleState {
        final String mId;
        boolean mEnabled = true;
        String mMedia;
        String mCondition;
        String mTarget;
        String mExtraActions;

        CfRuleState(String id) {
            mId = id;
        }
    }

    private static class CbRuleState {
        final String mId;
        boolean mEnabled = false;
        String mCondition;
        String mMedia;

        CbRuleState(String id, String condition, String media) {
            mId = id;
            mCondition = condition;
            mMedia = media;
        }
    }

    public SscXmlBuilder() {
        initDefaultCfRules();
        initDefaultCbRules();
    }

    private void initDefaultCfRules() {
        // CD - no media
        addDefaultCfRule("call-diversion-unconditional", DISABLED, null, null, null,
                DEFAULT_CFU_EXTRA_ACTIONS);
        addDefaultCfRule("call-diversion-busy", DISABLED, "busy", null, "tel:+1234567890",
                DEFAULT_CF_EXTRA_ACTIONS);
        addDefaultCfRule("call-diversion-no-reply", DISABLED, "no-answer", null, "tel:+1234567890",
                DEFAULT_CF_EXTRA_ACTIONS);
        addDefaultCfRule("call-diversion-not-reachable", DISABLED, "not-reachable",
                null, "tel:+1234567890", DEFAULT_CF_EXTRA_ACTIONS);
        addDefaultCfRule("call-diversion-not-loggedin", DISABLED, "not-registered",
                null, "tel:+1234567890", DEFAULT_CF_EXTRA_ACTIONS);

        // CD - CFU audio
        addDefaultCfRule("call-diversion-unconditional-audio", DISABLED, null, "audio", "",
                DEFAULT_CFU_EXTRA_ACTIONS);

        // CD video
        addDefaultCfRule("call-diversion-unconditional-video", DISABLED, null, "video",
                "tel:+1234567890", DEFAULT_CFU_EXTRA_ACTIONS);
        addDefaultCfRule("call-diversion-busy-video", DISABLED, "busy", "video",
                "tel:+1234567890", DEFAULT_CF_EXTRA_ACTIONS);
        addDefaultCfRule("call-diversion-no-reply-video", DISABLED, "no-answer", "video",
                "tel:+1234567890", DEFAULT_CF_EXTRA_ACTIONS);
        addDefaultCfRule("call-diversion-not-reachable-video", DISABLED, "not-reachable",
                "video", "tel:+1234567890", DEFAULT_CF_EXTRA_ACTIONS);
        addDefaultCfRule("call-diversion-not-loggedin-video", DISABLED, "not-registered",
                "video", "tel:+1234567890", DEFAULT_CF_EXTRA_ACTIONS);
    }

    private void addDefaultCfRule(String id, boolean enabled, String condition, String media,
            String target, String extraActions) {
        CfRuleState rule = new CfRuleState(id);
        rule.mEnabled = enabled;
        rule.mCondition = condition;
        rule.mMedia = media;
        rule.mTarget = target;
        rule.mExtraActions = extraActions;
        mCfRules.put(id, rule);
    }

    private void initDefaultCbRules() {
        // ICB
        mIcbRules.put(SscXmlFormat.RULE_ID_BAIC,
                new CbRuleState(SscXmlFormat.RULE_ID_BAIC, null, null));
        mIcbRules.put(SscXmlFormat.RULE_ID_BIC_WR,
                new CbRuleState(SscXmlFormat.RULE_ID_BIC_WR, "roaming", null));
        mIcbRules.put(SscXmlFormat.RULE_ID_ACR,
                new CbRuleState(SscXmlFormat.RULE_ID_ACR, "anonymous", null));

        // OCB
        mOcbRules.put(RULE_ID_BAOC_AUDIO,
                new CbRuleState(RULE_ID_BAOC_AUDIO, null, "audio"));
        mOcbRules.put(SscXmlFormat.RULE_ID_BOIC,
                new CbRuleState(SscXmlFormat.RULE_ID_BOIC, "international", null));
        mOcbRules.put(SscXmlFormat.RULE_ID_BOIC_EXHC,
                new CbRuleState(SscXmlFormat.RULE_ID_BOIC_EXHC,
                        "international-exHC", null));
    }

    /**
     * Sets whether Call Waiting is active in the configuration.
     */
    public SscXmlBuilder setCallWaiting(boolean active) {
        mCwActive = active;
        return this;
    }

    /**
     * Sets whether Call Forwarding is active in the configuration.
     */
    public SscXmlBuilder setCallForwardingActive(boolean active) {
        mCfActive = active;
        return this;
    }

    /**
     * Sets the No Reply Timer value for Call Forwarding.
     */
    public SscXmlBuilder setNoReplyTimer(int seconds) {
        mNoReplyTimer = seconds;
        return this;
    }

    /**
     * Configures a specific Call Forwarding rule using Android reason constants.
     */
    public SscXmlBuilder setCallForwarding(int condition, boolean enabled, String target) {
        String ruleId = mapConditionToRuleId(condition);
        if (ruleId != null) {
            CfRuleState rule = mCfRules.get(ruleId);
            if (rule != null) {
                rule.mEnabled = enabled;
                if (target != null) {
                    rule.mTarget = target;
                }
            }
        }
        return this;
    }

    /**
     * Sets whether OIP is active in the configuration.
     */
    public SscXmlBuilder setOipActive(boolean active) {
        mOipActive = active;
        return this;
    }

    /**
     * Sets whether OIR is active in the configuration.
     */
    public SscXmlBuilder setOirActive(boolean active) {
        mOirActive = active;
        return this;
    }

    /**
     * Sets the default behaviour for OIR.
     */
    public SscXmlBuilder setOirDefaultBehaviour(String behaviour) {
        mOirDefaultBehaviour = behaviour;
        return this;
    }

    /**
     * Sets whether TIP is active in the configuration.
     */
    public SscXmlBuilder setTipActive(boolean active) {
        mTipActive = active;
        return this;
    }

    /**
     * Sets whether TIR is active in the configuration.
     */
    public SscXmlBuilder setTirActive(boolean active) {
        mTirActive = active;
        return this;
    }

    /**
     * Sets the default behaviour for TIR.
     */
    public SscXmlBuilder setTirDefaultBehaviour(String behaviour) {
        mTirDefaultBehaviour = behaviour;
        return this;
    }

    /**
     * Builds the entire XML document.
     */
    public String build() {
        return ENTIRE_DOC_TEMPLATE
                .replace("{cw_section}", buildCwSection())
                .replace("{cf_section}", buildCfSection())
                .replace("{cf_serv_cap}", CF_SERV_CAP_TEMPLATE)
                .replace("{oip_section}", buildOipSection())
                .replace("{oir_section}", buildOirSection())
                .replace("{tip_section}", buildTipSection())
                .replace("{tir_section}", buildTirSection())
                .replace("{icb_section}", buildIcbSection())
                .replace("{ocb_section}", buildOcbSection());
    }


    /**
     * Builds the {@code <ss:communication-diversion>} XML element for Call Forwarding
     * query response.
     */
    public String buildCfXml(int condition, boolean enabled, String target) {
        String ruleId = mapConditionToRuleId(condition);
        if (ruleId == null) {
            return "";
        }

        CfRuleState defaultRule = mCfRules.get(ruleId);

        // Create rule XML for fragment
        String ruleXml = CF_RULE_TEMPLATE
                .replace("{rule_id}", ruleId)
                .replace("{rule_deactivated}", !enabled ? "<ss:rule-deactivated/>" : "")
                .replace("{condition}", defaultRule.mCondition != null
                        ? "<ss:" + defaultRule.mCondition + "/>" : "")
                .replace("{media}",
                        "<ss:media>audio</ss:media>") // Tests expect audio media in fragment
                .replace("{target}", target != null
                        ? "<ss:target>" + target + "</ss:target>" : "")
                .replace("{extra_actions}", ""); // No extra actions in fragments

        String noReplyTimerTag = "";
        if (condition == CDIV_CF_REASON_NO_REPLY) {
            noReplyTimerTag = "<ss:NoReplyTimer>" + mNoReplyTimer + "</ss:NoReplyTimer>";
        }

        return CF_QUERY_RESP_TEMPLATE
                .replace("{no_reply_timer_tag}", noReplyTimerTag)
                .replace("{cf_rule}", ruleXml);
    }

    /**
     * Builds the Call Waiting XML fragment.
     */
    public String buildCwXml(boolean active) {
        return CW_TEMPLATE
                .replace("{cw_active}", String.valueOf(active))
                .replace("{xmlns_decls}", XMLNS_SS);
    }

    /**
     * Builds the OIP XML fragment.
     */
    public String buildOipXml(boolean active) {
        return OIP_TEMPLATE
                .replace("{oip_active}", String.valueOf(active))
                .replace("{xmlns_decls}", XMLNS_SS);
    }

    /**
     * Builds the OIR XML fragment.
     */
    public String buildOirXml(boolean active, String defaultBehaviour) {
        return OIR_TEMPLATE
                .replace("{oir_active}", String.valueOf(active))
                .replace("{oir_default_behaviour}", defaultBehaviour)
                .replace("{xmlns_decls}", XMLNS_SS);
    }

    /**
     * Builds the TIP XML fragment.
     */
    public String buildTipXml(boolean active) {
        return TIP_TEMPLATE
                .replace("{tip_active}", String.valueOf(active))
                .replace("{xmlns_decls}", XMLNS_SS);
    }

    /**
     * Builds the TIR XML fragment.
     */
    public String buildTirXml(boolean active, String defaultBehaviour) {
        return TIR_TEMPLATE
                .replace("{tir_active}", String.valueOf(active))
                .replace("{tir_default_behaviour}", defaultBehaviour)
                .replace("{xmlns_decls}", XMLNS_SS);
    }

    /**
     * Builds Incoming Call Barring XML fragment for query response.
     */
    public String buildIcbXml(int cbType, boolean enabled) {
        String ruleId = mapIcbTypeToRuleId(cbType);
        if (ruleId == null) {
            return "";
        }
        CbRuleState rule = mIcbRules.get(ruleId);
        String conditionTag = rule.mCondition != null ? "<ss:" + rule.mCondition + "/>" : "";
        String mediaTag = rule.mMedia != null ? "<ss:media>" + rule.mMedia + "</ss:media>" : "";

        String ruleXml = ICB_RULE_TEMPLATE
                .replace("{rule_id}", ruleId)
                .replace("{rule_deactivated}", !enabled ? "<ss:rule-deactivated/>" : "")
                .replace("{condition}", conditionTag)
                .replace("{media}", mediaTag);

        return ICB_QUERY_RESP_TEMPLATE
                .replace("{icb_rule}", ruleXml);
    }

    /**
     * Builds Outgoing Call Barring XML fragment for query response.
     */
    public String buildOcbXml(int cbType, boolean enabled) {
        String ruleId = mapOcbTypeToRuleId(cbType);
        if (ruleId == null) {
            return "";
        }
        CbRuleState rule = mOcbRules.get(ruleId);
        String conditionTag = rule.mCondition != null ? "<ss:" + rule.mCondition + "/>" : "";
        String mediaTag = rule.mMedia != null ? "<ss:media>" + rule.mMedia + "</ss:media>" : "";

        String ruleXml = OCB_RULE_TEMPLATE
                .replace("{rule_id}", ruleId)
                .replace("{rule_deactivated}", !enabled ? "<ss:rule-deactivated/>" : "")
                .replace("{condition}", conditionTag)
                .replace("{media}", mediaTag);

        return OCB_QUERY_RESP_TEMPLATE
                .replace("{ocb_rule}", ruleXml);
    }

    private String buildCwSection() {
        return CW_TEMPLATE
                .replace("{cw_active}", String.valueOf(mCwActive))
                .replace("{xmlns_decls}", "");
    }

    private String buildCfSection() {
        StringBuilder rulesBuilder = new StringBuilder();
        for (CfRuleState rule : mCfRules.values()) {
            String ruleXml = CF_RULE_TEMPLATE
                    .replace("{rule_id}", rule.mId)
                    .replace("{rule_deactivated}",
                            !rule.mEnabled ? "<ss:rule-deactivated/>" : "")
                    .replace("{condition}",
                            rule.mCondition != null ? "<ss:" + rule.mCondition + "/>" : "")
                    .replace("{media}",
                            rule.mMedia != null ? "<ss:media>" + rule.mMedia + "</ss:media>" : "")
                    .replace("{target}", rule.mTarget != null
                            ? "<ss:target>" + rule.mTarget + "</ss:target>" : "")
                    .replace("{extra_actions}",
                            rule.mExtraActions != null ? rule.mExtraActions : "");
            rulesBuilder.append(ruleXml);
        }

        return CF_SECTION_TEMPLATE
                .replace("{cf_active}", String.valueOf(mCfActive))
                .replace("{no_reply_timer}", String.valueOf(mNoReplyTimer))
                .replace("{cf_rules}", rulesBuilder.toString());
    }

    private String buildOipSection() {
        return OIP_TEMPLATE
                .replace("{oip_active}", String.valueOf(mOipActive))
                .replace("{xmlns_decls}", "");
    }

    private String buildOirSection() {
        return OIR_TEMPLATE
                .replace("{oir_active}", String.valueOf(mOirActive))
                .replace("{oir_default_behaviour}", mOirDefaultBehaviour)
                .replace("{xmlns_decls}", "");
    }

    private String buildTipSection() {
        return TIP_TEMPLATE
                .replace("{tip_active}", String.valueOf(mTipActive))
                .replace("{xmlns_decls}", "");
    }

    private String buildTirSection() {
        return TIR_TEMPLATE
                .replace("{tir_active}", String.valueOf(mTirActive))
                .replace("{tir_default_behaviour}", mTirDefaultBehaviour)
                .replace("{xmlns_decls}", "");
    }

    private String buildIcbSection() {
        StringBuilder rulesBuilder = new StringBuilder();
        for (CbRuleState rule : mIcbRules.values()) {
            String ruleXml = ICB_RULE_TEMPLATE
                    .replace("{rule_id}", rule.mId)
                    .replace("{rule_deactivated}", !rule.mEnabled ? "<ss:rule-deactivated/>" : "")
                    .replace("{condition}",
                            rule.mCondition != null ? "<ss:" + rule.mCondition + "/>" : "")
                    .replace("{media}",
                            rule.mMedia != null ? "<ss:media>" + rule.mMedia + "</ss:media>" : "");
            rulesBuilder.append(ruleXml);
        }
        return ICB_SECTION_TEMPLATE
                .replace("{icb_active}", String.valueOf(mIcbActive))
                .replace("{icb_rules}", rulesBuilder.toString());
    }

    private String buildOcbSection() {
        StringBuilder rulesBuilder = new StringBuilder();
        for (CbRuleState rule : mOcbRules.values()) {
            String ruleXml = OCB_RULE_TEMPLATE
                    .replace("{rule_id}", rule.mId)
                    .replace("{rule_deactivated}", !rule.mEnabled ? "<ss:rule-deactivated/>" : "")
                    .replace("{condition}",
                            rule.mCondition != null ? "<ss:" + rule.mCondition + "/>" : "")
                    .replace("{media}",
                            rule.mMedia != null ? "<ss:media>" + rule.mMedia + "</ss:media>" : "");
            rulesBuilder.append(ruleXml);
        }
        return OCB_SECTION_TEMPLATE
                .replace("{ocb_active}", String.valueOf(mOcbActive))
                .replace("{ocb_rules}", rulesBuilder.toString());
    }

    private String mapConditionToRuleId(int condition) {
        return switch (condition) {
            case CDIV_CF_REASON_UNCONDITIONAL -> "call-diversion-unconditional-audio";
            case CDIV_CF_REASON_BUSY -> "call-diversion-busy";
            case CDIV_CF_REASON_NO_REPLY -> "call-diversion-no-reply";
            case CDIV_CF_REASON_NOT_REACHABLE -> "call-diversion-not-reachable";
            default -> null;
        };
    }

    private String mapIcbTypeToRuleId(int cbType) {
        return switch (cbType) {
            case ImsUtImplBase.CALL_BARRING_ALL_INCOMING -> SscXmlFormat.RULE_ID_BAIC;
            case ImsUtImplBase.CALL_BLOCKING_INCOMING_WHEN_ROAMING ->
                    SscXmlFormat.RULE_ID_BIC_WR;
            case ImsUtImplBase.CALL_BARRING_ANONYMOUS_INCOMING -> SscXmlFormat.RULE_ID_ACR;
            default -> null;
        };
    }

    private String mapOcbTypeToRuleId(int cbType) {
        return switch (cbType) {
            case ImsUtImplBase.CALL_BARRING_ALL_OUTGOING -> RULE_ID_BAOC_AUDIO;
            case ImsUtImplBase.CALL_BARRING_OUTGOING_INTL -> SscXmlFormat.RULE_ID_BOIC;
            case ImsUtImplBase.CALL_BARRING_OUTGOING_INTL_EXCL_HOME ->
                    SscXmlFormat.RULE_ID_BOIC_EXHC;
            default -> null;
        };
    }
}
